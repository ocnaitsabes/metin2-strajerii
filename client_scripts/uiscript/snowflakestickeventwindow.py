import uiScriptLocale
import localeInfo
import app

# ¸®¼Ò½º °æ·Î Æú´õ
PUBLIC_PATH										= "d:/ymir work/ui/public/"
PATTERN_PATH									= "d:/ymir work/ui/pattern/"
ROOT_PATH										= "d:/ymir work/ui/minigame/snowflake_stick/"

# ÀüÃ¼ UI À©µµ¿ì Å©±â
WINDOW_WIDTH									= 296
WINDOW_HEIGHT									= 290

# ¼³¸í ÆäÀÌÁöÀÇ ¼³¸í ¹è°æ Å©±â
PAGE_DESCRIPTION_WINDOW_BACKGROUND_WIDTH		= 274
PAGE_DESCRIPTION_WINDOW_BACKGROUND_HEIGHT		= 220

# º¸»ó±³È¯ ÆäÀÌÁöÀÇ ¹è°æ Å©±â
PAGE_EXCHANGE_REWARD_WINDOW_BACKGROUND_WIDTH	= 274
PAGE_EXCHANGE_REWARD_WINDOW_BACKGROUND_HEIGHT	= 246

# ½½·Ô Å©±â
SLOT_WIDTH										= 32
SLOT_HEIGHT										= 32

window = {
	"name"		: "snowflake_stick_event_window",
	"style"		: ("movable", "float", ),

	"x"			: SCREEN_WIDTH / 2 - WINDOW_WIDTH / 2,
	"y"			: SCREEN_HEIGHT / 2 - WINDOW_HEIGHT / 2,
	
	"width"		: WINDOW_WIDTH,
	"height"	: WINDOW_HEIGHT,

	"children" :
	(
		{
			"name"		: "board",
			"type"		: "board_with_titlebar",
			
			"x"			: 0,
			"y"			: 0,
			
			"width"		: WINDOW_WIDTH,
			"height"	: WINDOW_HEIGHT,
			
			# ·ÎÄ« : ´«²É ¸·´ë ÀÌº¥Æ®
			"title"		: uiScriptLocale.SNOWFLAKE_STICK_EVENT_TITLE,

			"children" :
			(
				# (page1) ¼³¸í ÆäÀÌÁö À©µµ¿ì
				{
					"name"		: "page_desc_window",
					"type"		: "window",
					"x"			: 0,
					"y"			: 0,
					"width"		: WINDOW_WIDTH,
					"height"	: WINDOW_HEIGHT,
					"style"		: ("not_pick", ),

					"children"	:
					(
						{
							"name"		: "desc_window_background",
							"type"		: "outline_window",
							"x"			: 10,
							"y"			: 32,
							"width"		: PAGE_DESCRIPTION_WINDOW_BACKGROUND_WIDTH,
							"height"	: PAGE_DESCRIPTION_WINDOW_BACKGROUND_HEIGHT,
						},

						{
							"name"			: "exchange_reward_button",
							"type"			: "button",
							"x"				: 103,
							"y"				: 257,
							# ·ÎÄ« : º¸»ó±³È¯
							"text"			: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_REWARD_BUTTON_TEXT,
							"default_image" : PUBLIC_PATH + "large_button_01.sub",
							"over_image"	: PUBLIC_PATH + "large_button_02.sub",
							"down_image"	: PUBLIC_PATH + "large_button_03.sub",
						},
					),
				},

				# (page2) º¸»ó ±³È¯ ÆäÀÌÁö À©µµ¿ì
				{
					"name"		: "page_exchange_reward_window",
					"type"		: "window",
					"x"			: 0,
					"y"			: 0,
					"width"		: WINDOW_WIDTH,
					"height"	: WINDOW_HEIGHT,
					"style"		: ("not_pick", ),

					"children"	:
					(
						# ¹è°æ
						{
							"name"		: "exchange_reward_window_background",
							"type"		: "outline_window",
							"x"			: 10,
							"y"			: 32,
							"width"		: PAGE_EXCHANGE_REWARD_WINDOW_BACKGROUND_WIDTH,
							"height"	: PAGE_EXCHANGE_REWARD_WINDOW_BACKGROUND_HEIGHT,
						},

						# ÇÏÀ§ Á¦¸ñÁÙ 1
						{
							"name"	: "exchange_sub_title_background_1",
							"type"	: "image",
							"x"		: 12,
							"y"		: 32,			
							"image"	: ROOT_PATH + "sub_title_bg_img.sub",

							"children"	:
							(
								{
									"name"		: "exchange_sub_title_1_text",
									"type"		: "text",
									"x"			: 0,
									"y"			: 0,
									"all_align"	: "center",
									# ·ÎÄ« : ´«²É ¸·´ë ±³È¯
									"text"		: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_PAGE_SUBTITLE_1,
								},
							),
						},

						# ÇÏÀ§ Á¦¸ñÁÙ 2
						{
							"name"	: "exchange_sub_title_background_2",
							"type"	: "image",
							"x"		: 12,
							"y"		: 139,			
							"image"	: ROOT_PATH + "sub_title_bg_img.sub",

							"children"	:
							(
								{
									"name"		: "exchange_sub_title_2_text",
									"type"		: "text",
									"x"			: 0,
									"y"			: 0,
									"all_align"	: "center",
									# ·ÎÄ« : ÀÌº¥Æ® ±â°£ ³» 3È¸ ±³È¯ °¡´É!
									"text"		: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_PAGE_SUBTITLE_2,
								},
							),
						},

						# ´«²É ¸·´ë ±³È¯ À©µµ¿ì
						{
							"name"		: "exchange_stick_window",
							"type"		: "window",
							"x"			: 12,
							"y"			: 54,
							"width"		: 270,
							"height"	: 77,

							"children"	:
							(
								# 2Ä­Â¥¸® ºó½½·Ô
								{
									"name"		: "2slot_background_img",
									"type"		: "image",
									"x"			: 20 - 12,
									"y"			: 59 - 54,
									"width"		: 42,
									"height"	: 74,
									"image"		: ROOT_PATH + "empty_2slot_img.sub",
								},

								# ´«µ¢ÀÌ Á¶°¢ ¾ÆÀÌÄÜ ÀÌ¹ÌÁö
								{
									"name"		: "snow_ball_img",
									"type"		: "image",
									"x"			: 25 - 12,
									"y"			: 64 - 54,
									"width"		: 32,
									"height"	: 32,
									"image"		: ROOT_PATH + "snow_ball_img.sub",
								},

								# ´«µ¢ÀÌ Á¶°¢ °³¼ö
								{
									"name"		: "snow_ball_count_bg_img",
									"type"		: "image",
									"x"			: 61 - 12,
									"y"			: 70 - 54,
									"width"		: 33,
									"height"	: 18,
									"image"		: ROOT_PATH + "count_text_bg_img.sub",

									"children"	:
									(
										{
											"name"		: "snow_ball_count_text",
											"type"		: "text",
											"x"			: 0,
											"y"			: 0,
											"all_align"	: "center",
											"text"		: "",
										},
									),
								},

								# ³ª¹«°¡Áö Á¶°¢ ¾ÆÀÌÄÜ ÀÌ¹ÌÁö
								{
									"name"		: "tree_branch_img",
									"type"		: "image",
									"x"			: 25 - 12,
									"y"			: 96 - 54,
									"width"		: 32,
									"height"	: 32,
									"image"		: ROOT_PATH + "tree_branch_img.sub",
								},

								# ³ª¹«°¡Áö Á¶°¢ °³¼ö
								{
									"name"		: "tree_branch_count_bg_img",
									"type"		: "image",
									"x"			: 61 - 12,
									"y"			: 102 - 54,
									"width"		: 33,
									"height"	: 18,
									"image"		: ROOT_PATH + "count_text_bg_img.sub",

									"children"	:
									(
										{
											"name"		: "tree_branch_count_text",
											"type"		: "text",
											"x"			: 0,
											"y"			: 0,
											"all_align"	: "center",
											"text"		: "",
										},
									),
								},

								# ¿À¸¥ÂÊ ¹æÇâ È­»ìÇ¥ ÀÌ¹ÌÁö
								{
									"name"		: "right_arrow_img",
									"type"		: "image",
									"x"			: 116 - 12,
									"y"			: 70 - 54,
									"width"		: 46,
									"height"	: 50,
									"image"		: ROOT_PATH + "right_arrow_img.sub",
								},

								# ´«²É¸·´ë ½½·Ô
								{
									"name"		: "snowflake_stick_slot_bg_img",
									"type"		: "image",
									"x"			: 180 - 12,
									"y"			: 59 - 54,
									"width"		: 42,
									"height"	: 42,
									"image"		: ROOT_PATH + "empty_slot_img.sub",

									"children"	:
									(
										{
											"name"		: "snowflake_stick_slot",
											"type"		: "slot",
											"x"			: 5,
											"y"			: 5,
											"width"		: SLOT_WIDTH,
											"height"	: SLOT_HEIGHT,

											"slot" : ( { "index":0, "x":0, "y":0, "width":SLOT_WIDTH, "height":SLOT_HEIGHT, }, ),
										},
									),
								},

								# ´«²É¸·´ë ±³È¯°¡´É °³¼ö
								{
									"name"		: "snowflake_stick_exchange_count_bg_img",
									"type"		: "image",
									"x"			: 221 - 12,
									"y"			: 70 - 54,
									"width"		: 33,
									"height"	: 18,
									"image"		: ROOT_PATH + "count_text_bg_img.sub",

									"children"	:
									(
										{
											"name"		: "snowflake_stick_exchange_count_text",
											"type"		: "text",
											"x"			: 0,
											"y"			: 0,
											"all_align"	: "center",
											"text"		: "",
										},
									),
								},

								# ´«²É ¸·´ë ±³È¯¹öÆ°
								{
									"name"			: "snowflake_stick_exchange_button",
									"type"			: "button",
									"x"				: 184 - 12,
									"y"				: 106 - 54,
									# ·ÎÄ« : ±³È¯ÇÏ±â
									"text"			: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_BUTTON_TEXT,
									"default_image" : PUBLIC_PATH + "large_button_01.sub",
									"over_image"	: PUBLIC_PATH + "large_button_02.sub",
									"down_image"	: PUBLIC_PATH + "large_button_03.sub",
								},

								# ¹°À½Ç¥
								{
									"name"			: "help_button",
									"type"			: "button",
									"x"				: 259 - 12,
									"y"				: 71 - 54,
									"default_image"	: PATTERN_PATH + "q_mark_01.tga",
									"over_image"	: PATTERN_PATH + "q_mark_02.tga",
									"down_image"	: PATTERN_PATH + "q_mark_01.tga",
								},					

							),
						},

						# Æê ±³È¯ À©µµ¿ì
						{
							"name"		: "exchange_pet_bg_img",
							"type"		: "image",
							"x"			: 16,
							"y"			: 164,
							"width"		: 262,
							"height"	: 52,
							"image"		: ROOT_PATH + "exchange_mout_pet_bg_img.sub",

							"children"	:
							(
								# Æê ¾ÆÀÌÅÛ ½½·Ô
								{
									"name"		: "reward_pet_slot",
									"type"		: "slot",
									"x"			: 117,
									"y"			: 10,
									"width"		: SLOT_WIDTH,
									"height"	: SLOT_HEIGHT,

									"slot" : ( { "index":0, "x":0, "y":0, "width":SLOT_WIDTH, "height":SLOT_HEIGHT, }, ),
								},

								# Æê ±³È¯½Ã ÇÊ¿äÇÑ ´«²É¸·´ë ¾ÆÀÌÅÛ ½½·Ô
								{
									"name"		: "reward_pet_stick_slot",
									"type"		: "slot",
									"x"			: 10,
									"y"			: 10,
									"width"		: SLOT_WIDTH,
									"height"	: SLOT_HEIGHT,

									"slot" : ( { "index":0, "x":0, "y":0, "width":SLOT_WIDTH, "height":SLOT_HEIGHT, }, ),
								},

								# Æê ±³È¯ À©µµ¿ì ¿À¸¥ÂÊ È­»ìÇ¥
								{
									"name"		: "reward_pet_right_arrow",
									"type"		: "window",
									"x"			: 70,
									"y"			: 11,
									"width"		: 25,
									"height"	: 30,
								},

								# Æê ±³È¯ °¡´É È½¼ö
								{
									"name"		: "reward_pet_exchange_count_window",
									"type"		: "window",
									"x"			: 194,
									"y"			: 5,
									"width"		: 33,
									"height"	: 18,

									"children"	:
									(
										{
											"name"		: "reward_pet_exchange_count_text",
											"type"		: "text",
											"x"			: 0,
											"y"			: 0,
											"all_align"	: "center",
											"text"		: "",
										},
									),
								},

								# Æê ±³È¯¹öÆ°
								{
									"name"			: "reward_pet_exchange_button",
									"type"			: "button",
									"x"				: 168,
									"y"				: 27,
									# ·ÎÄ« : ±³È¯ÇÏ±â
									"text"			: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_BUTTON_TEXT,
									"default_image" : PUBLIC_PATH + "large_button_01.sub",
									"over_image"	: PUBLIC_PATH + "large_button_02.sub",
									"down_image"	: PUBLIC_PATH + "large_button_03.sub",
								},
							),
						},

						# ¸¶¿îÆ® ±³È¯ À©µµ¿ì
						{
							"name"		: "exchange_mount_bg_img",
							"type"		: "image",
							"x"			: 16,
							"y"			: 220,
							"width"		: 262,
							"height"	: 52,
							"image"		: ROOT_PATH + "exchange_mout_pet_bg_img.sub",

							"children"	:
							(
								# ¸¶¿îÆ® ¾ÆÀÌÅÛ ½½·Ô
								{
									"name"		: "reward_mount_slot",
									"type"		: "slot",
									"x"			: 117,
									"y"			: 10,
									"width"		: SLOT_WIDTH,
									"height"	: SLOT_HEIGHT,

									"slot" : ( { "index":0, "x":0, "y":0, "width":SLOT_WIDTH, "height":SLOT_HEIGHT, }, ),
								},

								# ¸¶¿îÆ® ±³È¯½Ã ÇÊ¿äÇÑ ´«²É¸·´ë ¾ÆÀÌÅÛ ½½·Ô
								{
									"name"		: "reward_mount_stick_slot",
									"type"		: "slot",
									"x"			: 10,
									"y"			: 10,
									"width"		: SLOT_WIDTH,
									"height"	: SLOT_HEIGHT,

									"slot" : ( { "index":0, "x":0, "y":0, "width":SLOT_WIDTH, "height":SLOT_HEIGHT, }, ),
								},

								# ¸¶¿îÆ® ±³È¯ À©µµ¿ì ¿À¸¥ÂÊ È­»ìÇ¥
								{
									"name"		: "reward_mount_right_arrow",
									"type"		: "window",
									"x"			: 70,
									"y"			: 11,
									"width"		: 25,
									"height"	: 30,
								},

								# ¸¶¿îÆ® ±³È¯ °¡´É È½¼ö
								{
									"name"		: "reward_mount_exchange_count_window",
									"type"		: "window",
									"x"			: 194,
									"y"			: 5,
									"width"		: 33,
									"height"	: 18,

									"children"	:
									(
										{
											"name"		: "reward_mount_exchange_count_text",
											"type"		: "text",
											"x"			: 0,
											"y"			: 0,
											"all_align"	: "center",
											"text"		: "",
										},
									),
								},

								# ¸¶¿îÆ® ±³È¯¹öÆ°
								{
									"name"			: "reward_mount_exchange_button",
									"type"			: "button",
									"x"				: 168,
									"y"				: 27,
									# ·ÎÄ« : ±³È¯ÇÏ±â
									"text"			: uiScriptLocale.SNOWFLAKE_STICK_EVENT_EXCHANGE_BUTTON_TEXT,
									"default_image" : PUBLIC_PATH + "large_button_01.sub",
									"over_image"	: PUBLIC_PATH + "large_button_02.sub",
									"down_image"	: PUBLIC_PATH + "large_button_03.sub",
								},
							),
						},
					),
				},
			),
		},
	),
}