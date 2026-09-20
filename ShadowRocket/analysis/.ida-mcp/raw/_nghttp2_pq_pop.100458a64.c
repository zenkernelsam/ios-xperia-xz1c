// _nghttp2_pq_pop @ 0x100458a64
__int64 __fastcall nghttp2_pq_pop(__int64 result)
{
  __int64 v1; // x8

  v1 = *(_QWORD *)(result + 16);
  if ( v1 )
  {
    **(_QWORD **)result = *(_QWORD *)(*(_QWORD *)result + 8 * v1 - 8);
    ***(_QWORD ***)result = 0;
    *(_QWORD *)(result + 16) = v1 - 1;
    return sub_100458A9C();
  }
  return result;
}
