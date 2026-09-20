// _jq_yy_switch_to_buffer @ 0x1003d067c
__int64 __fastcall jq_yy_switch_to_buffer(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x9
  __int64 v6; // x8
  __int64 v7; // x10
  __int64 v8; // x9
  __int64 v9; // x10
  _BYTE *v10; // x10

  result = sub_1003D0198(a2);
  v5 = *(_QWORD *)(a2 + 40);
  if ( v5 )
  {
    v6 = *(_QWORD *)(a2 + 24);
    v7 = *(_QWORD *)(v5 + 8 * v6);
    if ( v7 != a1 )
    {
      if ( v7 )
      {
        **(_BYTE **)(a2 + 64) = *(_BYTE *)(a2 + 48);
        v5 = *(_QWORD *)(a2 + 40);
        v6 = *(_QWORD *)(a2 + 24);
        *(_QWORD *)(*(_QWORD *)(v5 + 8 * v6) + 16LL) = *(_QWORD *)(a2 + 64);
        *(_DWORD *)(*(_QWORD *)(v5 + 8 * v6) + 28LL) = *(_DWORD *)(a2 + 52);
      }
      *(_QWORD *)(v5 + 8 * v6) = a1;
      v8 = *(_QWORD *)(a2 + 40);
      v9 = *(_QWORD *)(v8 + 8 * v6);
      *(_DWORD *)(a2 + 52) = *(_DWORD *)(v9 + 28);
      v10 = *(_BYTE **)(v9 + 16);
      *(_QWORD *)(a2 + 64) = v10;
      *(_QWORD *)(a2 + 128) = v10;
      *(_QWORD *)(a2 + 8) = **(_QWORD **)(v8 + 8 * v6);
      *(_BYTE *)(a2 + 48) = *v10;
      *(_DWORD *)(a2 + 80) = 1;
    }
  }
  return result;
}
