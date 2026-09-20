// _ngtcp2_vec_split_at @ 0x100499b84
_QWORD *__fastcall ngtcp2_vec_split_at(_QWORD *result, _QWORD *a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x8
  bool v4; // cc
  unsigned __int64 v5; // x8

  v3 = a2[1];
  v4 = v3 > a3;
  v5 = v3 - a3;
  if ( !v4 )
    sub_10052C358(result, a2);
  *result = *a2 + a3;
  result[1] = v5;
  a2[1] = a3;
  return result;
}
