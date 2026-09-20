// _stack_restore @ 0x1003bf8ac
__int64 __fastcall stack_restore(__int64 a1)
{
  int v2; // w9
  int i; // w8
  __int64 v4; // x0
  __int64 v5; // x1
  __int64 v6; // x22
  __int64 v7; // x20
  __int64 v8; // x21
  __int64 v9; // x1
  __int64 v10; // x8
  int v11; // w9

  v2 = *(_DWORD *)(a1 + 80);
  for ( i = *(_DWORD *)(a1 + 68); i != v2; i = *(_DWORD *)(a1 + 68) )
  {
    if ( i == *(_DWORD *)(a1 + 76) )
    {
      v4 = stack_pop(a1);
      jv_free(v4, v5);
    }
    else
    {
      if ( i != *(_DWORD *)(a1 + 72) )
        sub_100522F90();
      sub_1003BF9C0(a1);
    }
    v2 = *(_DWORD *)(a1 + 80);
  }
  if ( !v2 )
    return 0;
  v6 = *(_QWORD *)(a1 + 56) + v2;
  v7 = *(_QWORD *)(v6 + 32);
  *(int32x2_t *)(a1 + 72) = vrev64_s32(*(int32x2_t *)v6);
  v8 = *(unsigned int *)(v6 + 8);
  if ( (unsigned int)jv_get_kind(*(_QWORD *)(a1 + 88), *(_QWORD *)(a1 + 96)) == 6 )
  {
    if ( (v8 & 0x80000000) != 0 )
      sub_100522FB8();
    *(_QWORD *)(a1 + 88) = jv_array_slice(*(_QWORD *)(a1 + 88), *(_QWORD *)(a1 + 96), 0, v8);
    *(_QWORD *)(a1 + 96) = v9;
  }
  else
  {
    *(_DWORD *)(v6 + 8) = 0;
  }
  jv_free(*(_QWORD *)(a1 + 104), *(_QWORD *)(a1 + 112));
  *(_OWORD *)(a1 + 104) = *(_OWORD *)(v6 + 16);
  *(_DWORD *)(a1 + 120) = *(_DWORD *)(v6 + 12);
  v10 = *(int *)(a1 + 80);
  v11 = *(_DWORD *)(*(_QWORD *)(a1 + 56) + v10 - 4);
  if ( *(_DWORD *)(a1 + 68) == (_DWORD)v10 )
    *(_DWORD *)(a1 + 68) = v10 + 48;
  *(_DWORD *)(a1 + 80) = v11;
  return v7;
}
