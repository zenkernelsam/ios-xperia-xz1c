// _ngtcp2_objalloc_clear @ 0x10048db1c
__int64 __fastcall ngtcp2_objalloc_clear(_QWORD *a1)
{
  ngtcp2_opl_clear(a1 + 7);
  return ngtcp2_balloc_clear(a1);
}
