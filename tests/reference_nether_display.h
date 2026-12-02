// Exact pinned 4jcraft lightmap arithmetic; only disabled effect calls adapted.
// Source SHA256 414e753d13e1847e66ea01dbdf584cfdaa1ef489b9c7d1f9a7e4f579dd804e18
static float referenceNetherDisplay(Level* level,int i){float skyDarken1=.2f,blr=0;
float darken = skyDarken1 * 0.95f + 0.05f;
			float sky = level->dimension->brightnessRamp[i / 16] * darken;
			float block = level->dimension->brightnessRamp[i % 16] * (blr * 0.1f + 1.5f);

			if (level->lightningBoltTime > 0)
			{
				sky = level->dimension->brightnessRamp[i / 16];
			}

			float rs = sky * (skyDarken1 * 0.65f + 0.35f);
			float gs = sky * (skyDarken1 * 0.65f + 0.35f);
			float bs = sky;

			float rb = block;
			float gb = block * ((block * 0.6f + 0.4f) * 0.6f + 0.4f);
			float bb = block * ((block * block) * 0.6f + 0.4f);

			float _r = (rs + rb);
			float _g = (gs + gb);
			float _b = (bs + bb);

			_r = _r * 0.96f + 0.03f;
			_g = _g * 0.96f + 0.03f;
			_b = _b * 0.96f + 0.03f;

			if (level->dimension->id == 1)
			{
				_r = (0.22f + rb * 0.75f);
				_g = (0.28f + gb * 0.75f);
				_b = (0.25f + bb * 0.75f);
			}

			if (false)
			{
				float scale = 0.f;
				{
					float dist = 1.0f / _r;
					if (dist > (1.0f / _g))
					{
						dist = (1.0f / _g);
					}
					if (dist > (1.0f / _b))
					{
						dist = (1.0f / _b);
					}
					_r = _r * (1.0f - scale) + (_r * dist) * scale;
					_g = _g * (1.0f - scale) + (_g * dist) * scale;
					_b = _b * (1.0f - scale) + (_b * dist) * scale;
				}
			}

			float brightness = 0.0f;	// 4J - TODO - was mc->options->gamma;
			if (_r > 1) _r = 1;
			if (_g > 1) _g = 1;
			if (_b > 1) _b = 1;

			float ir = 1 - _r;
			float ig = 1 - _g;
			float ib = 1 - _b;
			ir = 1 - (ir * ir * ir * ir);
			ig = 1 - (ig * ig * ig * ig);
			ib = 1 - (ib * ib * ib * ib);
			_r = _r * (1 - brightness) + ir * brightness;
			_g = _g * (1 - brightness) + ig * brightness;
			_b = _b * (1 - brightness) + ib * brightness;


			_r = _r * 0.96f + 0.03f;
			_g = _g * 0.96f + 0.03f;
			_b = _b * 0.96f + 0.03f;


			if (_r > 1) _r = 1;
			if (_g > 1) _g = 1;
			if (_b > 1) _b = 1;
			if (_r < 0) _r = 0;
			if (_g < 0) _g = 0;
			if (_b < 0) _b = 0;

			int a = 255;
			int r = (int) (_r * 255);
			int g = (int) (_g * 255);
			int b = (int) (_b * 255);
return (_r+_g+_b)/3.f;
}
