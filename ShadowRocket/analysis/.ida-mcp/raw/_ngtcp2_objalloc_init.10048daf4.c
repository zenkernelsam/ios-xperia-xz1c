// _ngtcp2_objalloc_init @ 0x10048daf4
__int64 __fastcall ngtcp2_objalloc_init(_QWORD *a1, __int64 a2, __int64 a3)
{
  ngtcp2_balloc_init(a1, a2, a3);
  return ngtcp2_opl_init(a1 + 7);
}
