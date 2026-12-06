import app
import ui
import item
import player

MAX_VISIBLE_ROWS = 5
ROW_HEIGHT = 38
ROW_WIDTH = 199
BOARD_WIDTH = 215
ITEM_EXPIRE_SECONDS = 10.0
STARTUP_GRACE_SECONDS = 2.0


def _FormatNumber(n):
	try:
		return "{:,}".format(int(n)).replace(",", ".")
	except Exception:
		return str(n)


class DropNotifyWindow(ui.BoardWithTitleBar):
	def __init__(self):
		ui.BoardWithTitleBar.__init__(self)
		self.entries = []
		self.rows = []
		self.lastElk = None
		self.lastInvCounts = None
		self.initTime = app.GetTime()
		self.__BuildUI()

	def __del__(self):
		ui.BoardWithTitleBar.__del__(self)

	def __BuildUI(self):
		self.SetSize(BOARD_WIDTH, 42 + ROW_HEIGHT)
		self.SetPosition(12, 260)
		self.AddFlag("movable")
		self.AddFlag("float")
		self.SetTitleName("Drop-uri")
		self.SetCloseEvent(ui.__mem_func__(self.__OnClickClose))

		for i in xrange(MAX_VISIBLE_ROWS):
			rowBg = ui.Bar()
			rowBg.SetParent(self)
			rowBg.SetPosition(8, 34 + i * (ROW_HEIGHT + 2))
			rowBg.SetSize(ROW_WIDTH, ROW_HEIGHT)
			rowBg.SetColor(0xAA0C0C0C)
			rowBg.Hide()

			iconImg = ui.ExpandedImageBox()
			iconImg.SetParent(rowBg)
			iconImg.SetPosition(4, 3)
			iconImg.Hide()

			textLine = ui.TextLine()
			textLine.SetParent(rowBg)
			textLine.SetPosition(42, 12)
			textLine.SetOutline()
			textLine.Show()

			self.rows.append((rowBg, iconImg, textLine))

		self.Hide()

	def __OnClickClose(self):
		self.entries = []
		self.Hide()

	def Destroy(self):
		self.entries = []
		self.rows = []
		self.Hide()

	def __GetInventorySnapshot(self):
		counts = {}
		pageSize = getattr(player, "INVENTORY_PAGE_SIZE", 45)
		pageCount = getattr(player, "INVENTORY_PAGE_COUNT", 4)
		totalSlots = pageSize * pageCount
		for slot in xrange(totalSlots):
			vnum = player.GetItemIndex(slot)
			if vnum > 0:
				cnt = player.GetItemCount(slot)
				if cnt <= 0:
					cnt = 1
				counts[vnum] = counts.get(vnum, 0) + cnt
		return counts

	def OnRefreshStatus(self):
		try:
			curElk = player.GetElk()
		except Exception:
			return

		if self.lastElk is None:
			self.lastElk = curElk
			return

		delta = curElk - self.lastElk
		self.lastElk = curElk

		if delta > 0 and (app.GetTime() - self.initTime) >= STARTUP_GRACE_SECONDS:
			self.AddYang(delta)

	def OnRefreshInventory(self):
		try:
			curCounts = self.__GetInventorySnapshot()
		except Exception:
			return

		if self.lastInvCounts is None:
			self.lastInvCounts = curCounts
			return

		now = app.GetTime()
		if (now - self.initTime) >= STARTUP_GRACE_SECONDS:
			for vnum, newTotal in curCounts.iteritems():
				oldTotal = self.lastInvCounts.get(vnum, 0)
				if newTotal > oldTotal:
					self.AddItem(vnum, newTotal - oldTotal)

		self.lastInvCounts = curCounts

	def __GetIconPath(self, vnum):
		try:
			item.SelectItem(vnum)
			iconPath = item.GetIconImageFileName()
			if iconPath:
				return iconPath
		except Exception:
			pass
		if vnum == 1:
			return "d:/ymir work/ui/game/windows/money_icon.sub"
		return ""

	def AddYang(self, amount):
		now = app.GetTime()
		for e in self.entries:
			if e["key"] == "YANG":
				e["count"] += amount
				e["text"] = "+%s Yang" % _FormatNumber(e["count"])
				e["expire"] = now + ITEM_EXPIRE_SECONDS
				self.__RefreshVisuals()
				return

		self.entries.insert(0, {
			"key": "YANG",
			"vnum": 1,
			"count": amount,
			"text": "+%s Yang" % _FormatNumber(amount),
			"color": 0xFFFFD766,
			"icon": self.__GetIconPath(1),
			"expire": now + ITEM_EXPIRE_SECONDS,
		})
		self.entries = self.entries[:MAX_VISIBLE_ROWS]
		self.__RefreshVisuals()

	def AddItem(self, vnum, count):
		now = app.GetTime()
		key = "ITEM_%d" % vnum
		name = "Item #%d" % vnum
		try:
			item.SelectItem(vnum)
			n = item.GetItemName()
			if n:
				name = n
		except Exception:
			pass

		for e in self.entries:
			if e["key"] == key:
				e["count"] += count
				e["text"] = "+%dx %s" % (e["count"], name) if e["count"] > 1 else "+%s" % name
				e["expire"] = now + ITEM_EXPIRE_SECONDS
				self.__RefreshVisuals()
				return

		self.entries.insert(0, {
			"key": key,
			"vnum": vnum,
			"count": count,
			"text": "+%dx %s" % (count, name) if count > 1 else "+%s" % name,
			"color": 0xFFD8F8D8,
			"icon": self.__GetIconPath(vnum),
			"expire": now + ITEM_EXPIRE_SECONDS,
		})
		self.entries = self.entries[:MAX_VISIBLE_ROWS]
		self.__RefreshVisuals()

	def __RefreshVisuals(self):
		count = len(self.entries)
		if count == 0:
			self.Hide()
			return

		boardHeight = 42 + count * (ROW_HEIGHT + 2)
		self.SetSize(BOARD_WIDTH, boardHeight)

		for i in xrange(MAX_VISIBLE_ROWS):
			rowBg, iconImg, textLine = self.rows[i]
			if i < count:
				e = self.entries[i]
				rowBg.Show()
				textLine.SetPackedFontColor(e["color"])
				txt = e["text"]
				if len(txt) > 24:
					txt = txt[:23] + ".."
				textLine.SetText(txt)

				if e["icon"]:
					try:
						iconImg.LoadImage(e["icon"])
						w = iconImg.GetWidth()
						h = iconImg.GetHeight()
						if w > 0 and h > 0:
							scale = min(32.0 / float(w), 32.0 / float(h), 1.0)
							iconImg.SetScale(scale, scale)
							ox = 4 + int((32 - w * scale) * 0.5)
							oy = 3 + int((32 - h * scale) * 0.5)
							iconImg.SetPosition(ox, oy)
						iconImg.Show()
					except Exception:
						iconImg.Hide()
				else:
					iconImg.Hide()
			else:
				rowBg.Hide()

		if not self.IsShow():
			self.Show()

	def OnUpdate(self):
		if not self.entries:
			return
		now = app.GetTime()
		before = len(self.entries)
		self.entries = [e for e in self.entries if e["expire"] > now]
		if len(self.entries) != before:
			self.__RefreshVisuals()
