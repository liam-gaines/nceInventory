#pragma once
//#pragma message(__FILE__" was compiled")

enum class KeyState : std::uint8_t
{
	Down,
	Holding,
	Released,
	Count
};

// Using Windows virtual key system to make translation easier.
enum class KeyCode : std::uint8_t
{
	Key_MouseMove       = 0x00,
	Key_MouseLeft       = 0x01,
	Key_MouseRight      = 0x02,
	Key_MouseMiddle     = 0x04,
	Key_Mouse4          = 0x05,
	Key_Mouse5          = 0x06,
	Key_Back            = 0x08,
	Key_Tab             = 0x09,
	Key_Enter           = 0x0D,
	Key_Shift           = 0x10,
	Key_Control         = 0x11,
	Key_Alt             = 0x12,
	Key_CapsLock        = 0x14,
	Key_Escape          = 0x1B,
	Key_Space           = 0x20,
	Key_PageUp          = 0x21,
	Key_PageDown        = 0x22,
	Key_End             = 0x23,
	Key_Home            = 0x24,
	Key_Left            = 0x25,
	Key_Up              = 0x26,
	Key_Right           = 0x27,
	Key_Down            = 0x28,
	Key_PrintScreen     = 0x2C,
	Key_Insert          = 0x2D,
	Key_Delete          = 0x2E,
	Key_0				= '0',
	Key_1				= '1',
	Key_2				= '2',
	Key_3				= '3',
	Key_4				= '4',
	Key_5				= '5',
	Key_6				= '6',
	Key_7				= '7',
	Key_8				= '8',
	Key_9				= '9',
	Key_A				= 'A',
	Key_B				= 'B',
	Key_C				= 'C',
	Key_D				= 'D',
	Key_E				= 'E',
	Key_F				= 'F',
	Key_G				= 'G',
	Key_H				= 'H',
	Key_I				= 'I', 
	Key_J				= 'J',
	Key_K				= 'K',
	Key_L				= 'L',
	Key_M				= 'M',
	Key_N				= 'N',
	Key_O				= 'O',
	Key_P				= 'P',
	Key_Q				= 'Q',
	Key_R				= 'R',
	Key_S				= 'S',
	Key_T				= 'T',
	Key_U				= 'U',
	Key_V				= 'V',
	Key_W				= 'W',
	Key_X				= 'X',
	Key_Y				= 'Y',
	Key_Z				= 'Z',
	Numpad0				= 0x60,
	Numpad1				= 0x61,
	Numpad2				= 0x62,
	Numpad3				= 0x63,
	Numpad4				= 0x64,
	Numpad5				= 0x65,
	Numpad6				= 0x66,
	Numpad7				= 0x67,
	Numpad8				= 0x68,
	Numpad9				= 0x69,
	Key_F1				= 0x70,
	Key_F2				= 0x71,
	Key_F3				= 0x72,
	Key_F4				= 0x73,
	Key_F5				= 0x74,
	Key_F6				= 0x75,
	Key_F7				= 0x76,
	Key_F8				= 0x77,
	Key_F9				= 0x78,
	Key_F10				= 0x79,
	Key_F11				= 0x7A,
	Key_F12				= 0x7B,
	Numlock				= 0x90,
	Scroll				= 0x91,
	ShiftL				= 0xA0,
	ShiftR				= 0xA1,
	ControlL			= 0xA2,
	ControlR			= 0xA3,
	MenuL				= 0xA4,
	MenuR				= 0xA5,
	//Virtual key 0xC1 to 0xDA is reserved so we can use these for gamepad actions
	//The added value is equivalent to the bit that represents the button according "XINPUT_GAMEPAD"s standard for buttons
	GamepadDPadUp		= 0xC1 + 0,
	GamepadDPadDown		= 0xC1 + 1,
	GamepadDPadLeft		= 0xC1 + 2,
	GamepadDPadRight	= 0xC1 + 3,
	GamepadStart		= 0xC1 + 4,
	GamepadBack			= 0xC1 + 5,
	GamepadLThumb		= 0xC1 + 6,
	GamepadRThumb		= 0xC1 + 7,
	GamepadRB			= 0xC1 + 8,
	GamepadLB			= 0xC1 + 9,
	GamepadA			= 0xC1 + 12,
	GamepadB			= 0xC1 + 13,
	GamepadX			= 0xC1 + 14,
	GamepadY			= 0xC1 + 15,
	GamepadLT,			//Not implemented
	GamepadRT,			//Not implemented
	GamepadLStickMove,	//Not implemented
	GamepadRStickMove,	//Not implemented   
	Count
};

struct KeyCombo
{
	KeyCode key;
	KeyState state;
	std::vector<KeyCode> comboKeys;

	KeyCombo(KeyCode k, KeyState s, std::vector<KeyCode> keys)
		: key(k), state(s), comboKeys(std::move(keys))
	{
		std::sort(comboKeys.begin(), comboKeys.end());
		comboKeys.erase(std::unique(comboKeys.begin(), comboKeys.end()), comboKeys.end());
	}

	bool operator==(const KeyCombo& other) const
	{
		return	key == other.key &&
				state == other.state &&
				comboKeys == other.comboKeys;
	}
};