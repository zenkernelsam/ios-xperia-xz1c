// _ngtcp2_objalloc_frame_chain_get @ 0x100487808
__int64 __fastcall ngtcp2_objalloc_frame_chain_get(_QWORD *a1)
{
  __int64 result; // x0
  __int64 v3; // [xsp+8h] [xbp-18h] BYREF

  result = ngtcp2_opl_pop(a1 + 7);
  if ( !result )
  {
    if ( (unsigned int)ngtcp2_balloc_get(a1, &v3, 0xA8u) )
      return 0;
    else
      return v3;
  }
  return result;
}
