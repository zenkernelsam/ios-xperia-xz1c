// sub_1000C1C14 @ 0x1000c1c14
__int64 __fastcall sub_1000C1C14(__int64 a1, const void **a2)
{
  __int64 v4; // x8
  int v5; // w9
  __int64 v6; // x0
  const void *v7; // x1
  size_t v8; // x2
  __int64 result; // x0

  sub_1000C1614(a1, *(_QWORD *)(a1 + 16) + 1LL);
  *(_BYTE *)(*(_QWORD *)(a1 + 32) + *(_QWORD *)(a1 + 16)) = *((_BYTE *)a2 + 17);
  v4 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v4 + 1;
  v5 = *((unsigned __int8 *)a2 + 17);
  if ( v5 == 4 )
  {
    v6 = a1;
    v7 = a2;
    v8 = 16;
  }
  else if ( v5 == 1 )
  {
    v6 = a1;
    v7 = a2;
    v8 = 4;
  }
  else
  {
    sub_1000C1614(a1, v4 + 2);
    *(_BYTE *)(*(_QWORD *)(a1 + 32) + (*(_QWORD *)(a1 + 16))++) = *((_BYTE *)a2 + 16);
    v7 = *a2;
    v8 = *((unsigned __int8 *)a2 + 16);
    v6 = a1;
  }
  sub_1000C15A0(v6, v7, v8);
  result = sub_1000C1614(a1, *(_QWORD *)(a1 + 16) + 2LL);
  *(_WORD *)(*(_QWORD *)(a1 + 32) + *(_QWORD *)(a1 + 16)) = *((_WORD *)a2 + 10);
  *(_QWORD *)(a1 + 16) += 2LL;
  return result;
}
