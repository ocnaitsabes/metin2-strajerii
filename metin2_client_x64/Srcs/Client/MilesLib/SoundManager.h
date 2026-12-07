#pragma once

#include "../eterBase/Singleton.h"
#include "SoundData.h"
#include "Type.h"

#include <array>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct ma_engine;

class CSoundManager : public CSingleton<CSoundManager>
{
public:
	enum
	{
		MUSIC_INSTANCE_MAX_NUM = 2,
		SOUND_INSTANCE_3D_MAX_NUM = 32,
	};

	CSoundManager();
	virtual ~CSoundManager();

	BOOL Create() const;
	void Destroy();

	void SetPosition(float fx, float fy, float fz);
	void SetDirection(float fxDir, float fyDir, float fzDir, float fxUp, float fyUp, float fzUp) const;
	void Update();

	float GetSoundScale() const;
	void SetSoundScale(float fScale);
	void SetAmbienceSoundScale(float fScale);
	void SetSoundVolume(float fVolume);
	void SetSoundVolumeRatio(float fRatio);
	void SetMusicVolume(float fVolume);
	void SetMusicVolumeRatio(float fRatio);
	void SetSoundVolumeGrade(int iGrade);
	void SetMusicVolumeGrade(int iGrade);
	void SaveVolume();
	void RestoreVolume();
	float GetSoundVolume() const;
	float GetMusicVolume() const;

	// Sound
	void PlaySound2D(const char* c_szFileName) const;
	void PlaySound3D(float fx, float fy, float fz, const char* c_szFileName, int iPlayCount = 1) const;
	void StopSound3D(int iIndex) const;
	int  PlayAmbienceSound3D(float fx, float fy, float fz, const char* c_szFileName, int iPlayCount = 1) const;
	void PlayCharacterSound3D(float fx, float fy, float fz, const char* c_szFileName, BOOL bCheckFrequency = FALSE);
	void SetSoundVolume3D(int iIndex, float fVolume) const;
	void StopAllSound3D();

	// Music
	void PlayMusic(const char* c_szFileName);
	void FadeInMusic(const char* c_szFileName, float fVolumeSpeed = 0.016f);
	void FadeOutMusic(const char* c_szFileName, float fVolumeSpeed = 0.016f);
	void FadeLimitOutMusic(const char* c_szFileName, float fLimitVolume, float fVolumeSpeed = 0.016f);
	void FadeOutAllMusic();
	void FadeAll();

	// Sound Node
	void UpdateSoundData(DWORD dwcurFrame, const NSound::TSoundDataVector* c_pSoundDataVector) const;
	void UpdateSoundData(float fx, float fy, float fz, DWORD dwcurFrame, const NSound::TSoundDataVector* c_pSoundDataVector) const;
	void UpdateSoundInstance(float fx, float fy, float fz, DWORD dwcurFrame, const NSound::TSoundInstanceVector* c_pSoundInstanceVector, BOOL bCheckFrequency = FALSE);
	void UpdateSoundInstance(DWORD dwcurFrame, const NSound::TSoundInstanceVector* c_pSoundInstanceVector) const;

protected:
	struct Impl;
	mutable std::unique_ptr<Impl> m_pImpl;

	float __ConvertGradeVolumeToApplyVolume(int nVolumeGrade) const;
	float __ConvertRatioVolumeToApplyVolume(float fVolumeRatio) const;

	mutable BOOL m_bInitialized;
	BOOL m_isSoundDisable;

	float m_fxPosition;
	float m_fyPosition;
	float m_fzPosition;

	float m_fSoundScale;
	float m_fAmbienceSoundScale;
	float m_fSoundVolume;
	float m_fMusicVolume;

	float m_fBackupMusicVolume;
	float m_fBackupSoundVolume;

	std::map<std::string, float> m_PlaySoundHistoryMap;
};
