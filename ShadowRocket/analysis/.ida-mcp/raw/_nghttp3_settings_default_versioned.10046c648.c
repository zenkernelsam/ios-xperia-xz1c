// _nghttp3_settings_default_versioned @ 0x10046c648
void __fastcall nghttp3_settings_default_versioned(int a1, _QWORD *a2)
{
  size_t v4; // x0

  v4 = nghttp3_settingslen_version();
  bzero(a2, v4);
  if ( (unsigned int)(a1 - 1) >= 2 )
  {
    if ( (unsigned int)(a1 - 3) > 1 )
      return;
    *((_OWORD *)a2 + 3) = xmmword_10066F7F0;
  }
  *a2 = 0x3FFFFFFFFFFFFFFFLL;
  a2[2] = 4096;
}
