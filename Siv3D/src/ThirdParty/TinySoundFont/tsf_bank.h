/* Private preset queries for the Siv3D TinySoundFont integration. Include after tsf.h. */
# pragma once

struct TSFB_Preset
{
	int bank, program, headerIndex;
	bool playable;
};

TSFB_Preset tsfb_preset(const tsf* f, int index);
void tsfb_apply_emu_attenuation(tsf* f);
bool tsfb_matches(const tsf* f, int index, int key, int velocity);

# ifdef TSFB_IMPLEMENTATION
// Apply the hardware compatibility factor once, before the bank is shared.
void tsfb_apply_emu_attenuation(tsf* f)
{
	for (int i = 0; i < f->presetNum; ++i)
	{
		auto& p = f->presets[i];
		for (int j = 0; j < p.regionNum; ++j)
			p.regions[j].attenuation *= 0.4f;
	}
}

TSFB_Preset tsfb_preset(const tsf* f, int index)
{
	const auto& p = f->presets[index];
	bool playable = false;
	for (int i = 0; i < p.regionNum; ++i)
	{
		const auto& z = p.regions[i];
		if (z.lokey <= z.hikey && z.lovel <= z.hivel && z.hivel != 0)
		{
			playable = true;
			break;
		}
	}
	return { p.bank, p.preset, p.headerIndex, playable };
}

bool tsfb_matches(const tsf* f, int index, int key, int velocity)
{
	const auto& p = f->presets[index];
	for (int i = 0; i < p.regionNum; ++i)
	{
		const auto& z = p.regions[i];
		if (z.lokey <= key && key <= z.hikey && z.lovel <= velocity && velocity <= z.hivel)
			return true;
	}
	return false;
}
# endif
