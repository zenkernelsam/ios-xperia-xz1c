// _nghttp3_settings_convert_to_latest @ 0x10046c6e8
__int64 __fastcall nghttp3_settings_convert_to_latest(__int64 a1, int a2, __int64 a3)
{
  if ( a2 != 4 )
  {
    a3 = a1;
    *(_OWORD *)a1 = 0u;
    *(_OWORD *)(a1 + 16) = 0u;
    *(_QWORD *)(a1 + 64) = 0;
    *(_OWORD *)(a1 + 32) = 0u;
    *(_OWORD *)(a1 + 48) = xmmword_10066F7F0;
    *(_QWORD *)a1 = 0x3FFFFFFFFFFFFFFFLL;
    *(_QWORD *)(a1 + 16) = 4096;
    sub_10046C750();
  }
  return a3;
}
