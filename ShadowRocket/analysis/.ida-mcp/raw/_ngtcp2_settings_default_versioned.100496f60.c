// _ngtcp2_settings_default_versioned @ 0x100496f60
void __fastcall ngtcp2_settings_default_versioned(int a1, __int64 a2)
{
  size_t v4; // x0

  v4 = ngtcp2_settingslen_version();
  bzero((void *)a2, v4);
  if ( (unsigned int)(a1 - 1) >= 2 )
  {
    if ( a1 != 3 )
    {
      if ( a1 != 4 )
        return;
      *(_QWORD *)(a2 + 208) = 125000;
      *(_DWORD *)(a2 + 216) = 20;
    }
    *(_OWORD *)(a2 + 184) = xmmword_10055F0D0;
  }
  *(_DWORD *)(a2 + 8) = 1;
  *(_QWORD *)(a2 + 24) = 333000000;
  *(_QWORD *)(a2 + 96) = 2;
  *(_QWORD *)(a2 + 40) = 1452;
  *(_QWORD *)(a2 + 112) = -1;
}
