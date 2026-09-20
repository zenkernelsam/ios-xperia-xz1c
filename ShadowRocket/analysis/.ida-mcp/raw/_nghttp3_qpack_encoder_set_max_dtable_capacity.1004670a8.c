// _nghttp3_qpack_encoder_set_max_dtable_capacity @ 0x1004670a8
__int64 __fastcall nghttp3_qpack_encoder_set_max_dtable_capacity(__int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8

  v2 = *(_QWORD *)(result + 72);
  if ( a2 < v2 )
    v2 = a2;
  if ( *(_QWORD *)(result + 80) != v2 )
  {
    *(_BYTE *)(result + 1028) |= 1u;
    if ( *(_QWORD *)(result + 1000) > v2 )
    {
      *(_QWORD *)(result + 1000) = v2;
      *(_QWORD *)(result + 80) = v2;
    }
    *(_QWORD *)(result + 1008) = v2;
  }
  return result;
}
