// _stack_pop @ 0x1003bf5bc
__int64 __fastcall stack_pop(__int64 a1)
{
  __int64 v2; // x8
  __int64 *v3; // x9
  __int64 v4; // x19
  __int64 v5; // x20
  int v6; // w9
  __int64 v7; // x1
  __int64 v8; // x10

  v2 = *(int *)(a1 + 76);
  v3 = (__int64 *)(*(_QWORD *)(a1 + 56) + v2);
  v4 = *v3;
  v5 = v3[1];
  if ( *(_DWORD *)(a1 + 68) == (_DWORD)v2 )
  {
    v6 = *((_DWORD *)v3 - 1);
  }
  else
  {
    v4 = jv_copy(*v3, v3[1]);
    v5 = v7;
    v8 = *(int *)(a1 + 76);
    LODWORD(v2) = *(_DWORD *)(a1 + 68);
    v6 = *(_DWORD *)(*(_QWORD *)(a1 + 56) + v8 - 4);
    if ( (_DWORD)v2 != (_DWORD)v8 )
      goto LABEL_5;
  }
  *(_DWORD *)(a1 + 68) = v2 + 24;
LABEL_5:
  *(_DWORD *)(a1 + 76) = v6;
  if ( !(unsigned int)jv_get_kind(v4, v5) )
    sub_100522F40();
  return v4;
}
