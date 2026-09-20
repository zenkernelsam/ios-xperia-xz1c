// _nghttp3_callbacks_convert_to_latest @ 0x100460ef0
_OWORD *__fastcall nghttp3_callbacks_convert_to_latest(_OWORD *a1, int a2, _OWORD *a3)
{
  if ( a2 != 4 )
  {
    a3 = a1;
    a1[8] = 0u;
    a1[9] = 0u;
    a1[6] = 0u;
    a1[7] = 0u;
    a1[4] = 0u;
    a1[5] = 0u;
    a1[2] = 0u;
    a1[3] = 0u;
    *a1 = 0u;
    a1[1] = 0u;
    sub_100460F48();
  }
  return a3;
}
