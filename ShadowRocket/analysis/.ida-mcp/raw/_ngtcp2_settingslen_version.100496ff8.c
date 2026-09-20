// _ngtcp2_settingslen_version @ 0x100496ff8
__int64 __fastcall ngtcp2_settingslen_version(int a1)
{
  __int64 v2; // x0

  if ( (unsigned int)(a1 - 1) < 4 )
    return qword_10066FC90[a1 - 1];
  v2 = ngtcp2_unreachable_fail("ngtcp2_settings.c", 103, "ngtcp2_settingslen_version");
  return ngtcp2_settings_convert_to_latest(v2);
}
