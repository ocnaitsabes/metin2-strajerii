#include "Stdafx.h"
#include "SoundManager.h"

#include "../EterBase/Timer.h"
#include "../EterPack/EterPackManager.h"

#define MA_NO_WASAPI
#define MA_ENABLE_DSOUND
#define MA_ENABLE_WINMM
#include <miniaudio.h>
#include <miniaudio.c>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

namespace
{
	struct MaSlot
	{
		ma_decoder decoder{};
		ma_sound sound{};
		bool initialized = false;
		std::string identity;
		float fadeTarget = 0.0f;
		float fadeSpeed = 0.0f;
		bool fading = false;
		bool stopOnFadeEnd = false;

		void Destroy()
		{
			if (initialized)
			{
				ma_sound_uninit(&sound);
				ma_decoder_uninit(&decoder);
				initialized = false;
			}
			identity.clear();
			fading = false;
			stopOnFadeEnd = false;
		}

		bool InitFromMemory(ma_engine* engine, const std::vector<uint8_t>& data, const std::string& id)
		{
			Destroy();
			if (data.empty())
				return false;
			ma_decoder_config decCfg = ma_decoder_config_init_default();
			if (ma_decoder_init_memory(data.data(), data.size(), &decCfg, &decoder) != MA_SUCCESS)
				return false;
			ma_sound_config sndCfg = ma_sound_config_init();
			sndCfg.pDataSource = &decoder;
			if (ma_sound_init_ex(engine, &sndCfg, &sound) != MA_SUCCESS)
			{
				ma_decoder_uninit(&decoder);
				return false;
			}
			identity = id;
			initialized = true;
			return true;
		}

		bool InitFromFile(ma_engine* engine, const std::string& path)
		{
			Destroy();
			ma_decoder_config decCfg = ma_decoder_config_init_default();
			if (ma_decoder_init_file(path.c_str(), &decCfg, &decoder) != MA_SUCCESS)
				return false;
			ma_sound_config sndCfg = ma_sound_config_init();
			sndCfg.pDataSource = &decoder;
			if (ma_sound_init_ex(engine, &sndCfg, &sound) != MA_SUCCESS)
			{
				ma_decoder_uninit(&decoder);
				return false;
			}
			identity = path;
			initialized = true;
			return true;
		}

		bool IsPlaying() const
		{
			return initialized && ma_sound_is_playing(&sound) == MA_TRUE;
		}

		void Play(bool loop = false)
		{
			if (!initialized)
				return;
			ma_sound_set_looping(&sound, loop ? MA_TRUE : MA_FALSE);
			ma_sound_seek_to_pcm_frame(&sound, 0);
			ma_sound_start(&sound);
		}

		void Stop()
		{
			if (initialized)
				ma_sound_stop(&sound);
		}

		void SetVolume(float v)
		{
			if (initialized)
				ma_sound_set_volume(&sound, std::clamp(v, 0.0f, 1.0f));
		}

		float GetVolume() const
		{
			return initialized ? ma_sound_get_volume(&sound) : 0.0f;
		}
	};
}

struct CSoundManager::Impl
{
	static constexpr size_t MAX_SOUND_CACHE_BYTES = 64 * 1024 * 1024;
	std::recursive_mutex mtx;
	ma_engine engine{};
	bool engineReady = false;
	std::unordered_map<std::string, std::vector<uint8_t>> fileCache;
	size_t fileCacheBytes = 0;
	std::unordered_map<std::string, std::unique_ptr<MaSlot>> sounds2D;
	std::array<MaSlot, CSoundManager::SOUND_INSTANCE_3D_MAX_NUM> sounds3D;
	std::array<MaSlot, CSoundManager::MUSIC_INSTANCE_MAX_NUM> musicSlots;
	int next3DSlot = 0;

	~Impl()
	{
		Shutdown();
	}

	bool Init()
	{
		if (engineReady)
			return true;
		ma_engine_config cfg = ma_engine_config_init();
		if (ma_engine_init(&cfg, &engine) != MA_SUCCESS)
			return false;
		engineReady = true;
		return true;
	}

	void Shutdown()
	{
		for (auto& kv : sounds2D)
			if (kv.second)
				kv.second->Destroy();
		sounds2D.clear();
		for (auto& s : sounds3D)
			s.Destroy();
		for (auto& m : musicSlots)
			m.Destroy();
		fileCache.clear();
		fileCacheBytes = 0;
		if (engineReady)
		{
			ma_engine_uninit(&engine);
			engineReady = false;
		}
	}

	bool IsIdentityInUse(const std::string& id) const
	{
		auto it2D = sounds2D.find(id);
		if (it2D != sounds2D.end() && it2D->second && it2D->second->initialized)
			return true;
		for (const auto& s : sounds3D)
			if (s.initialized && s.identity == id)
				return true;
		for (const auto& m : musicSlots)
			if (m.initialized && m.identity == id)
				return true;
		return false;
	}

	void EvictUnusedCacheIfNeeded()
	{
		if (fileCacheBytes <= MAX_SOUND_CACHE_BYTES)
			return;
		for (auto it = sounds2D.begin(); it != sounds2D.end();)
		{
			if (!it->second || !it->second->IsPlaying())
				it = sounds2D.erase(it);
			else
				++it;
		}
		for (auto it = fileCache.begin(); it != fileCache.end() && fileCacheBytes > MAX_SOUND_CACHE_BYTES;)
		{
			if (!IsIdentityInUse(it->first))
			{
				fileCacheBytes -= it->second.size();
				it = fileCache.erase(it);
			}
			else
				++it;
		}
	}

	const std::vector<uint8_t>* LoadBuffer(const char* c_szFileName)
	{
		if (!c_szFileName || !c_szFileName[0])
			return nullptr;
		std::string key(c_szFileName);
		auto it = fileCache.find(key);
		if (it != fileCache.end())
			return &it->second;

		CMappedFile mapped;
		LPCVOID pData = nullptr;
		if (CEterPackManager::Instance().Get(mapped, c_szFileName, &pData) && pData && mapped.Size() > 0)
		{
			EvictUnusedCacheIfNeeded();
			std::vector<uint8_t> buf(mapped.Size());
			memcpy(buf.data(), pData, mapped.Size());
			fileCacheBytes += buf.size();
			auto res = fileCache.emplace(std::move(key), std::move(buf));
			return &res.first->second;
		}
		return nullptr;
	}

	int Alloc3DSlot()
	{
		for (int i = 0; i < CSoundManager::SOUND_INSTANCE_3D_MAX_NUM; ++i)
		{
			if (!sounds3D[i].IsPlaying())
				return i;
		}
		int idx = next3DSlot;
		next3DSlot = (next3DSlot + 1) % CSoundManager::SOUND_INSTANCE_3D_MAX_NUM;
		return idx;
	}
};

CSoundManager::CSoundManager()
	: m_pImpl(std::make_unique<Impl>())
	, m_bInitialized(FALSE)
	, m_isSoundDisable(FALSE)
	, m_fxPosition(0.0f)
	, m_fyPosition(0.0f)
	, m_fzPosition(0.0f)
	, m_fSoundScale(200.0f)
	, m_fAmbienceSoundScale(1000.0f)
	, m_fSoundVolume(1.0f)
	, m_fMusicVolume(1.0f)
	, m_fBackupMusicVolume(0.0f)
	, m_fBackupSoundVolume(0.0f)
{
}

CSoundManager::~CSoundManager()
{
	Destroy();
}

BOOL CSoundManager::Create() const
{
	if (m_bInitialized)
		return TRUE;
	if (!m_pImpl)
		m_pImpl = std::make_unique<Impl>();
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	if (!m_pImpl->Init())
	{
		TraceError("CSoundManager::Create - miniaudio engine init failed");
		return FALSE;
	}
	m_bInitialized = TRUE;
	return TRUE;
}

void CSoundManager::Destroy()
{
	if (m_pImpl)
	{
		std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
		m_pImpl->Shutdown();
	}
	m_PlaySoundHistoryMap.clear();
	m_bInitialized = FALSE;
}

void CSoundManager::SetPosition(float fx, float fy, float fz)
{
	m_fxPosition = fx;
	m_fyPosition = fy;
	m_fzPosition = fz;
	if (m_bInitialized && m_pImpl && m_pImpl->engineReady)
		ma_engine_listener_set_position(&m_pImpl->engine, 0, fx, fz, fy);
}

void CSoundManager::SetDirection(float fxDir, float fyDir, float fzDir, float fxUp, float fyUp, float fzUp) const
{
	if (m_bInitialized && m_pImpl && m_pImpl->engineReady)
	{
		ma_engine_listener_set_direction(&m_pImpl->engine, 0, fxDir, fzDir, fyDir);
		ma_engine_listener_set_world_up(&m_pImpl->engine, 0, fxUp, fzUp, fyUp);
	}
}

void CSoundManager::Update()
{
	if (!m_bInitialized || !m_pImpl || !m_pImpl->engineReady)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);

	for (auto& m : m_pImpl->musicSlots)
	{
		if (!m.initialized || !m.fading)
			continue;
		float cur = m.GetVolume();
		float next = cur + m.fadeSpeed;
		if ((m.fadeSpeed > 0.0f && next >= m.fadeTarget) || (m.fadeSpeed < 0.0f && next <= m.fadeTarget))
		{
			m.SetVolume(m.fadeTarget);
			m.fading = false;
			if (m.stopOnFadeEnd && m.fadeTarget <= 0.001f)
			{
				m.Stop();
				m.stopOnFadeEnd = false;
			}
		}
		else
		{
			m.SetVolume(next);
		}
	}
}

float CSoundManager::GetSoundScale() const { return m_fSoundScale; }
void CSoundManager::SetSoundScale(float fScale) { m_fSoundScale = fScale; }
void CSoundManager::SetAmbienceSoundScale(float fScale) { m_fAmbienceSoundScale = fScale; }

float CSoundManager::__ConvertGradeVolumeToApplyVolume(int nVolumeGrade) const
{
	return std::clamp(static_cast<float>(nVolumeGrade) / 5.0f, 0.0f, 1.0f);
}

float CSoundManager::__ConvertRatioVolumeToApplyVolume(float fVolumeRatio) const
{
	return std::clamp(fVolumeRatio, 0.0f, 1.0f);
}

void CSoundManager::SetSoundVolume(float fVolume)
{
	if (m_isSoundDisable)
	{
		m_fBackupSoundVolume = std::clamp(fVolume, 0.0f, 1.0f);
		return;
	}
	m_fSoundVolume = std::clamp(fVolume, 0.0f, 1.0f);
}

void CSoundManager::SetSoundVolumeRatio(float fRatio)
{
	SetSoundVolume(__ConvertRatioVolumeToApplyVolume(fRatio));
}

void CSoundManager::SetMusicVolume(float fVolume)
{
	if (m_isSoundDisable)
	{
		m_fBackupMusicVolume = std::clamp(fVolume, 0.0f, 1.0f);
		return;
	}
	m_fMusicVolume = std::clamp(fVolume, 0.0f, 1.0f);
	if (m_pImpl)
	{
		std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
		for (auto& m : m_pImpl->musicSlots)
			if (m.initialized && !m.fading)
				m.SetVolume(m_fMusicVolume);
	}
}

void CSoundManager::SetMusicVolumeRatio(float fRatio)
{
	SetMusicVolume(__ConvertRatioVolumeToApplyVolume(fRatio));
}

void CSoundManager::SetSoundVolumeGrade(int iGrade)
{
	SetSoundVolume(__ConvertGradeVolumeToApplyVolume(iGrade));
}

void CSoundManager::SetMusicVolumeGrade(int iGrade)
{
	SetMusicVolume(__ConvertGradeVolumeToApplyVolume(iGrade));
}

void CSoundManager::SaveVolume()
{
	if (m_isSoundDisable)
		return;
	m_fBackupMusicVolume = m_fMusicVolume;
	m_fBackupSoundVolume = m_fSoundVolume;
	SetMusicVolume(0.0f);
	SetSoundVolume(0.0f);
	m_isSoundDisable = TRUE;
}

void CSoundManager::RestoreVolume()
{
	if (!m_isSoundDisable)
		return;
	m_isSoundDisable = FALSE;
	SetMusicVolume(m_fBackupMusicVolume);
	SetSoundVolume(m_fBackupSoundVolume);
}

float CSoundManager::GetSoundVolume() const { return m_fSoundVolume; }
float CSoundManager::GetMusicVolume() const { return m_fMusicVolume; }

void CSoundManager::PlaySound2D(const char* c_szFileName) const
{
	if (!m_bInitialized || !m_pImpl || !m_pImpl->engineReady || m_fSoundVolume <= 0.0f || !c_szFileName || !c_szFileName[0])
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);

	std::string key(c_szFileName);
	auto& slotPtr = m_pImpl->sounds2D[key];
	if (!slotPtr)
	{
		const auto* buf = m_pImpl->LoadBuffer(c_szFileName);
		if (!buf)
			return;
		auto slot = std::make_unique<MaSlot>();
		if (!slot->InitFromMemory(&m_pImpl->engine, *buf, key))
			return;
		ma_sound_set_spatialization_enabled(&slot->sound, MA_FALSE);
		slotPtr = std::move(slot);
	}
	slotPtr->SetVolume(m_fSoundVolume);
	slotPtr->Play(false);
}

void CSoundManager::PlaySound3D(float fx, float fy, float fz, const char* c_szFileName, int iPlayCount) const
{
	if (!m_bInitialized || !m_pImpl || !m_pImpl->engineReady || m_fSoundVolume <= 0.0f || !c_szFileName || !c_szFileName[0])
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);

	const auto* buf = m_pImpl->LoadBuffer(c_szFileName);
	if (!buf)
		return;

	int idx = m_pImpl->Alloc3DSlot();
	auto& slot = m_pImpl->sounds3D[idx];
	if (!slot.InitFromMemory(&m_pImpl->engine, *buf, c_szFileName))
		return;

	ma_sound_set_spatialization_enabled(&slot.sound, MA_TRUE);
	ma_sound_set_min_distance(&slot.sound, 100.0f);
	ma_sound_set_max_distance(&slot.sound, (std::max)(1000.0f, m_fSoundScale * 20.0f));
	ma_sound_set_attenuation_model(&slot.sound, ma_attenuation_model_linear);
	ma_sound_set_position(&slot.sound, fx, fz, fy);
	slot.SetVolume(m_fSoundVolume);
	slot.Play(iPlayCount == 0);
}

void CSoundManager::StopSound3D(int iIndex) const
{
	if (!m_pImpl || iIndex < 0 || iIndex >= SOUND_INSTANCE_3D_MAX_NUM)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	m_pImpl->sounds3D[iIndex].Stop();
}

int CSoundManager::PlayAmbienceSound3D(float fx, float fy, float fz, const char* c_szFileName, int iPlayCount) const
{
	if (!m_bInitialized || !m_pImpl || !m_pImpl->engineReady || m_fSoundVolume <= 0.0f || !c_szFileName || !c_szFileName[0])
		return -1;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);

	const auto* buf = m_pImpl->LoadBuffer(c_szFileName);
	if (!buf)
		return -1;

	int idx = m_pImpl->Alloc3DSlot();
	auto& slot = m_pImpl->sounds3D[idx];
	if (!slot.InitFromMemory(&m_pImpl->engine, *buf, c_szFileName))
		return -1;

	ma_sound_set_spatialization_enabled(&slot.sound, MA_TRUE);
	ma_sound_set_min_distance(&slot.sound, 200.0f);
	ma_sound_set_max_distance(&slot.sound, (std::max)(2000.0f, m_fAmbienceSoundScale * 4.0f));
	ma_sound_set_attenuation_model(&slot.sound, ma_attenuation_model_linear);
	ma_sound_set_position(&slot.sound, fx, fz, fy);
	slot.SetVolume(m_fSoundVolume);
	slot.Play(iPlayCount == 0);
	return idx;
}

void CSoundManager::PlayCharacterSound3D(float fx, float fy, float fz, const char* c_szFileName, BOOL bCheckFrequency)
{
	if (!c_szFileName || !c_szFileName[0])
		return;
	if (bCheckFrequency)
	{
		float curTime = CTimer::Instance().GetCurrentSecond();
		auto it = m_PlaySoundHistoryMap.find(c_szFileName);
		if (it != m_PlaySoundHistoryMap.end() && (curTime - it->second) < 0.3f)
			return;
		m_PlaySoundHistoryMap[c_szFileName] = curTime;
	}
	PlaySound3D(fx, fy, fz, c_szFileName);
}

void CSoundManager::SetSoundVolume3D(int iIndex, float fVolume) const
{
	if (!m_pImpl || iIndex < 0 || iIndex >= SOUND_INSTANCE_3D_MAX_NUM)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	m_pImpl->sounds3D[iIndex].SetVolume(fVolume * m_fSoundVolume);
}

void CSoundManager::StopAllSound3D()
{
	if (!m_pImpl)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	for (auto& s : m_pImpl->sounds3D)
		s.Stop();
}

void CSoundManager::PlayMusic(const char* c_szFileName)
{
	FadeInMusic(c_szFileName, 1.0f);
}

void CSoundManager::FadeInMusic(const char* c_szFileName, float fVolumeSpeed)
{
	if (!m_bInitialized || !m_pImpl || !m_pImpl->engineReady || !c_szFileName || !c_szFileName[0])
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);

	for (auto& m : m_pImpl->musicSlots)
	{
		if (m.initialized && m.identity == c_szFileName)
		{
			m.fadeTarget = m_fMusicVolume;
			m.fadeSpeed = (std::max)(0.005f, std::fabs(fVolumeSpeed));
			m.fading = true;
			m.stopOnFadeEnd = false;
			if (!m.IsPlaying())
				m.Play(true);
			return;
		}
	}

	// Pick free slot or slot 0
	MaSlot* target = &m_pImpl->musicSlots[0];
	for (auto& m : m_pImpl->musicSlots)
	{
		if (!m.IsPlaying())
		{
			target = &m;
			break;
		}
	}

	bool loaded = false;
	if (const auto* buf = m_pImpl->LoadBuffer(c_szFileName))
		loaded = target->InitFromMemory(&m_pImpl->engine, *buf, c_szFileName);
	else
		loaded = target->InitFromFile(&m_pImpl->engine, c_szFileName);

	if (!loaded)
		return;

	ma_sound_set_spatialization_enabled(&target->sound, MA_FALSE);
	target->SetVolume(0.0f);
	target->fadeTarget = m_fMusicVolume;
	target->fadeSpeed = (std::max)(0.005f, std::fabs(fVolumeSpeed));
	target->fading = true;
	target->stopOnFadeEnd = false;
	target->Play(true);
}

void CSoundManager::FadeOutMusic(const char* c_szFileName, float fVolumeSpeed)
{
	if (!m_pImpl || !c_szFileName)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	for (auto& m : m_pImpl->musicSlots)
	{
		if (m.initialized && m.identity == c_szFileName)
		{
			m.fadeTarget = 0.0f;
			m.fadeSpeed = -(std::max)(0.005f, std::fabs(fVolumeSpeed));
			m.fading = true;
			m.stopOnFadeEnd = true;
		}
	}
}

void CSoundManager::FadeLimitOutMusic(const char* c_szFileName, float fLimitVolume, float fVolumeSpeed)
{
	if (!m_pImpl || !c_szFileName)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	for (auto& m : m_pImpl->musicSlots)
	{
		if (m.initialized && m.identity == c_szFileName)
		{
			m.fadeTarget = std::clamp(fLimitVolume, 0.0f, m_fMusicVolume);
			m.fadeSpeed = -(std::max)(0.005f, std::fabs(fVolumeSpeed));
			m.fading = true;
			m.stopOnFadeEnd = (m.fadeTarget <= 0.001f);
		}
	}
}

void CSoundManager::FadeOutAllMusic()
{
	if (!m_pImpl)
		return;
	std::lock_guard<std::recursive_mutex> lock(m_pImpl->mtx);
	for (auto& m : m_pImpl->musicSlots)
	{
		if (m.initialized)
		{
			m.fadeTarget = 0.0f;
			m.fadeSpeed = -0.02f;
			m.fading = true;
			m.stopOnFadeEnd = true;
		}
	}
}

void CSoundManager::FadeAll()
{
	FadeOutAllMusic();
}

void CSoundManager::UpdateSoundData(DWORD dwcurFrame, const NSound::TSoundDataVector* c_pSoundDataVector) const
{
	if (!c_pSoundDataVector)
		return;
	for (const auto& s : *c_pSoundDataVector)
	{
		if (s.fTime == static_cast<float>(dwcurFrame))
			PlaySound2D(s.strSoundFileName.c_str());
	}
}

void CSoundManager::UpdateSoundData(float fx, float fy, float fz, DWORD dwcurFrame, const NSound::TSoundDataVector* c_pSoundDataVector) const
{
	if (!c_pSoundDataVector)
		return;
	for (const auto& s : *c_pSoundDataVector)
	{
		if (s.fTime == static_cast<float>(dwcurFrame))
			PlaySound3D(fx, fy, fz, s.strSoundFileName.c_str());
	}
}

void CSoundManager::UpdateSoundInstance(float fx, float fy, float fz, DWORD dwcurFrame, const NSound::TSoundInstanceVector* c_pSoundInstanceVector, BOOL bCheckFrequency)
{
	if (!c_pSoundInstanceVector)
		return;
	for (const auto& s : *c_pSoundInstanceVector)
	{
		if (s.dwFrame == dwcurFrame)
			PlayCharacterSound3D(fx, fy, fz, s.strSoundFileName.c_str(), bCheckFrequency);
	}
}

void CSoundManager::UpdateSoundInstance(DWORD dwcurFrame, const NSound::TSoundInstanceVector* c_pSoundInstanceVector) const
{
	if (!c_pSoundInstanceVector)
		return;
	for (const auto& s : *c_pSoundInstanceVector)
	{
		if (s.dwFrame == dwcurFrame)
			PlaySound2D(s.strSoundFileName.c_str());
	}
}
