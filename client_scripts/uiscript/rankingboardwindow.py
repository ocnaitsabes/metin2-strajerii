import uiScriptLocale

LOCALE_PATH = uiScriptLocale.WINDOWS_PATH

ROOT_PATH = "d:/ymir work/ui/game/guild/guildRankingList/"
PAGE_IMG_PATH = "d:/ymir work/ui/public/public_page_button/"
BACK_IMG_PATH = "d:/ymir work/ui/public/public_board_back/"

window = {
	"name" : "RankingBoardWindow",
	"style" : ("movable", "float",),

	"x" : (SCREEN_WIDTH -480) / 2,
	"y" : (SCREEN_HEIGHT - 384) / 2,

	"width" : 480,
	"height" : 384,

	"children" :
	(
		{
			"name" : "board",
			"type" : "board_with_titlebar",
			"style" : ("ltr",),

			"x" : 0,
			"y" : 0,

			"width" : 480,
			"height" : 378,

			"title" : "·©Å·",

			"children" :
			(							
				## ¼¾ÅÍ ¹é±×¶ó¿îµå ½ÃÀÛ
				## LeftTop
				{
					"name" : "LeftTop",
					"type" : "image",
					"x" : 17,
					"y" : 57,
					"image" : BACK_IMG_PATH+"boardback_mainboxlefttop.sub",
				},
				## RightTop
				{
					"name" : "RightTop",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 445,
					"y" : 57,
					"image" : BACK_IMG_PATH+"boardback_mainboxrighttop.sub",
				},
				## LeftBottom
				{
					"name" : "LeftBottom",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 17,
					"y" : 320,
					"image" : BACK_IMG_PATH+"boardback_mainboxleftbottom.sub",
				},
				## RightBottom
				{
					"name" : "RightBottom",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 445,
					"y" : 320,
					"image" : BACK_IMG_PATH+"boardback_mainboxrightbottom.sub",
				},
				## leftcenterImg
				{
					"name" : "leftcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17,
					"y" : 57+15,
					"image" : BACK_IMG_PATH+"boardback_leftcenterImg.tga",
					"rect" : (0.0, 0.0, 0, 14),
				},
				## rightcenterImg
				{
					"name" : "rightcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 444,
					"y" : 57+15,
					"image" : BACK_IMG_PATH+"boardback_rightcenterImg.tga",
					"rect" : (0.0, 0.0, 0, 14),
				},
				## topcenterImg
				{
					"name" : "topcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17+15,
					"y" :  57,
					"image" : BACK_IMG_PATH+"boardback_topcenterImg.tga",
					"rect" : (0.0, 0.0, 24, 0),
				},
				## bottomcenterImg
				{
					"name" : "bottomcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17+15,
					"y" : 320,
					"image" : BACK_IMG_PATH+"boardback_bottomcenterImg.tga",
					"rect" : (0.0, 0.0, 24, 0),
				},
				## centerImg
				{
					"name" : "centerImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17+15,
					"y" : 57+15,
					"image" : BACK_IMG_PATH+"boardback_centerImg.tga",
					"rect" : (0.0, 0.0, 24, 14),
				},
				## ¼¾ÅÍ ¹é±×¶ó¿îµå ³¡
				
				## ÄÃ·³ ÀÌ¸§
				{
					"name" : "ItemTypeImg",
					"type" : "expanded_image",
					"x" : 20,
					"y" : 60,
					"image" : ROOT_PATH+"ranking_list_menu.sub",
					"children" :
					(
						## Text
						{ "name" : "ColumnNameRank", "type" : "text", "style" : ("ltr",), "x" : 23, "y" : 4,  "text" : "¼øÀ§", "text_horizontal_align" : "center"},
						{ "name" : "ColumnNamePlayer", "type" : "text", "style" : ("ltr",), "x" : 115, "y" : 4, "text" : "ÀÌ¸§", "text_horizontal_align" : "center"},
						{ "name" : "ColumnNameRecord", "type" : "text", "style" : ("ltr",), "x" : 205, "y" : 4, "text" : "Á¡¼ö", "text_horizontal_align" : "center"},
						{ "name" : "ColumnNameRecord2", "type" : "text", "style" : ("ltr",), "x" : 270, "y" : 4, "text" : "Á¡¼ö", "text_horizontal_align" : "center"},
						{ "name" : "ColumnNameUpdateTime", "type" : "text", "style" : ("ltr",), "x" : 357, "y" : 4, "text" : "½Ã°£", "text_horizontal_align" : "center"},
					),
				},
				## ³» ±â·Ï º¸¿©ÁÙ°÷.
				## LeftTop
				{
					"name" : "LeftTop",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 17,
					"y" : 340,
					"image" : BACK_IMG_PATH+"boardback_mainboxlefttop.sub",
				},
				## RightTop
				{
					"name" : "RightTop",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 445,
					"y" : 340,
					"image" : BACK_IMG_PATH+"boardback_mainboxrighttop.sub",
				},
				## LeftBottom
				{
					"name" : "LeftBottom",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 17,
					"y" : 350,
					"image" : BACK_IMG_PATH+"boardback_mainboxleftbottom.sub",
				},
				## RightBottom
				{
					"name" : "RightBottom",
					"type" : "image",
					"style" : ("ltr",),
					"x" : 445,
					"y" : 350,
					"image" : BACK_IMG_PATH+"boardback_mainboxrightbottom.sub",
				},
				## topcenterImg
				{
					"name" : "topcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17+15,
					"y" :  340,
					"image" : BACK_IMG_PATH+"boardback_topcenterImg.tga",
					"rect" : (0.0, 0.0, 24, 0),
				},
				## bottomcenterImg
				{
					"name" : "bottomcenterImg",
					"type" : "expanded_image",
					"style" : ("ltr",),
					"x" : 17+15,
					"y" : 350,
					"image" : BACK_IMG_PATH+"boardback_bottomcenterImg.tga",
					"rect" : (0.0, 0.0, 24, 0),
				},
				## ¼¾ÅÍ ¹é±×¶ó¿îµå ³¡
			),
		},
	),
}
