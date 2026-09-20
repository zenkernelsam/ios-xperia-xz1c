// _ngtcp2_objalloc_rtb_entry_get @ 0x100494828
_QWORD *__fastcall ngtcp2_objalloc_rtb_entry_get(__int64 a1)
{
  _QWORD *result; // x0
  __int64 v3; // [xsp+8h] [xbp-18h] BYREF

  result = ngtcp2_opl_pop((_QWORD **)(a1 + 56));
  if ( !result )
  {
    if ( (unsigned int)ngtcp2_balloc_get((_QWORD *)a1, &v3, 0x78u) )
      return 0;
    else
      return (_QWORD *)v3;
  }
  return result;
}
