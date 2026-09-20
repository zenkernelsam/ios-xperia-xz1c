// _jq_yyrestart @ 0x1003d0538
__int64 __fastcall jq_yyrestart(__int64 a1, __int64 a2)
{
  __int64 v4; // x8
  __int64 v5; // x9
  _DWORD *buffer; // x0
  __int64 v7; // x0
  __int64 result; // x0
  __int64 v9; // x8
  __int64 v10; // x9
  __int64 v11; // x10
  _BYTE *v12; // x10

  v4 = *(_QWORD *)(a2 + 40);
  if ( v4 && (v5 = *(_QWORD *)(a2 + 24), *(_QWORD *)(v4 + 8 * v5))
    || (sub_1003D0198(a2),
        buffer = jq_yy_create_buffer(*(_QWORD *)(a2 + 8), 0x4000, a2),
        v5 = *(_QWORD *)(a2 + 24),
        *(_QWORD *)(*(_QWORD *)(a2 + 40) + 8 * v5) = buffer,
        (v4 = *(_QWORD *)(a2 + 40)) != 0) )
  {
    v7 = *(_QWORD *)(v4 + 8 * v5);
  }
  else
  {
    v7 = 0;
  }
  result = sub_1003D05E4(v7, a1, a2);
  v9 = *(_QWORD *)(a2 + 40);
  v10 = *(_QWORD *)(a2 + 24);
  v11 = *(_QWORD *)(v9 + 8 * v10);
  *(_DWORD *)(a2 + 52) = *(_DWORD *)(v11 + 28);
  v12 = *(_BYTE **)(v11 + 16);
  *(_QWORD *)(a2 + 64) = v12;
  *(_QWORD *)(a2 + 128) = v12;
  *(_QWORD *)(a2 + 8) = **(_QWORD **)(v9 + 8 * v10);
  *(_BYTE *)(a2 + 48) = *v12;
  return result;
}
