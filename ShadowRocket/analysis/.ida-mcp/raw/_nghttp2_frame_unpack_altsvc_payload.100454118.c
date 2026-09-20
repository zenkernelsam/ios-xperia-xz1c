// _nghttp2_frame_unpack_altsvc_payload @ 0x100454118
double __fastcall nghttp2_frame_unpack_altsvc_payload(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD *v4; // x8
  double result; // d0

  v4 = *(_QWORD **)(a1 + 16);
  if ( a4 )
  {
    *v4 = a3;
    v4[1] = a2;
    v4[2] = a3 + a2;
    v4[3] = a4 - a2;
  }
  else
  {
    *(_OWORD *)v4 = 0u;
    *((_OWORD *)v4 + 1) = 0u;
    return 0.0;
  }
  return result;
}
