// _ngtcp2_wf_update @ 0x100499bc8
__int64 *__fastcall ngtcp2_wf_update(__int64 *result, unsigned __int64 a2, __int64 a3)
{
  _OWORD *v3; // x9
  unsigned __int64 v4; // x10
  unsigned __int64 v5; // x11
  __int128 v6; // q0
  _OWORD *v7; // x8
  unsigned __int64 v8; // x12
  unsigned __int64 v9; // x13
  __int64 v10; // x9

  v3 = result + 1;
  v4 = result[1];
  if ( v4 <= a2 || (v5 = *result, a3 - result[6] > (unsigned __int64)*result) )
  {
    result[5] = a2;
    result[6] = a3;
    v6 = *(_OWORD *)(result + 5);
    *(_OWORD *)(result + 3) = v6;
    *v3 = v6;
    return result;
  }
  v7 = result + 3;
  if ( result[3] <= a2 )
  {
    result[5] = a2;
    result[6] = a3;
    *v7 = *(_OWORD *)(result + 5);
  }
  else
  {
    v8 = result[5];
    if ( v8 > a2 )
      goto LABEL_9;
    result[5] = a2;
    result[6] = a3;
  }
  v8 = a2;
LABEL_9:
  if ( a3 - result[4] > v5 )
  {
    *v3 = *(_OWORD *)(result + 5);
LABEL_11:
    result[5] = a2;
    result[6] = a3;
    *v7 = *(_OWORD *)(result + 5);
    return result;
  }
  v9 = a3 - result[2];
  if ( v9 > v5 )
  {
    *v3 = *v7;
    *v7 = *(_OWORD *)(result + 5);
LABEL_14:
    result[5] = a2;
    result[6] = a3;
    return result;
  }
  v10 = *(_QWORD *)v7;
  if ( v9 > v5 >> 2 && v4 == v10 )
    goto LABEL_11;
  if ( v9 > v5 >> 1 && v10 == v8 )
    goto LABEL_14;
  return result;
}
