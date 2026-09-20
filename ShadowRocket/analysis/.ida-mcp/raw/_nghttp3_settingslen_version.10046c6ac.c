// _nghttp3_settingslen_version @ 0x10046c6ac
__int64 __fastcall nghttp3_settingslen_version(int a1)
{
  __int64 v2; // x0

  if ( (unsigned int)(a1 - 1) < 4 )
    return qword_10066F800[a1 - 1];
  v2 = nghttp3_unreachable_fail("nghttp3_settings.c", 104, "nghttp3_settingslen_version");
  return nghttp3_settings_convert_to_latest(v2);
}
