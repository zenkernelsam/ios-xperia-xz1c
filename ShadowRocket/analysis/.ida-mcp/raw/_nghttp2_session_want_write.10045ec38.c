// _nghttp2_session_want_write @ 0x10045ec38 size=0xa4
bool __fastcall nghttp2_session_want_write(__int64 a1)
{
  __int64 v3; // x20
  __int64 v4; // x21

  if ( (*(_BYTE *)(a1 + 2740) & 2) != 0 )
    return 0;
  if ( *(_QWORD *)(a1 + 448) || *(_QWORD *)(a1 + 56) || *(_QWORD *)(a1 + 80) )
    return 1;
  v3 = a1 + 128;
  v4 = 8;
  while ( (unsigned int)nghttp2_pq_empty(v3) )
  {
    v3 += 40;
    if ( !--v4 )
      return *(_QWORD *)(a1 + 104) && *(_QWORD *)(a1 + 2504) < (unsigned __int64)*(unsigned int *)(a1 + 2668);
  }
  if ( *(int *)(a1 + 2636) > 0 )
    return 1;
  return *(_QWORD *)(a1 + 104) && *(_QWORD *)(a1 + 2504) < (unsigned __int64)*(unsigned int *)(a1 + 2668);
}