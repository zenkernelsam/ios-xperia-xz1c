// sub_10017B274 @ 0x10017b274
_QWORD *__fastcall sub_10017B274(__int64 a1, __int64 a2)
{
  size_t v4; // x1
  _QWORD *v5; // x0
  __int64 v6; // x1
  _QWORD *v7; // x20
  int v8; // w9
  unsigned __int8 v9; // w8

  sub_1000EB37C();
  if ( dword_10055F6C0[*(unsigned __int8 *)(a1 + 112)] )
    v4 = 248;
  else
    v4 = 168;
  v5 = calloc(1u, v4);
  v7 = v5;
  if ( *(_DWORD *)(a1 + 100) == 2 )
    v5[1] = sub_100265F9C(v5);
  v7[2] = a1;
  *((_BYTE *)v7 + 24) = 0;
  *((_BYTE *)v7 + 29) = a2;
  if ( *(_DWORD *)(a1 + 104) == 8 )
  {
    *(_WORD *)((char *)v7 + 27) = 8204;
  }
  else
  {
    v8 = dword_10055F540[*(unsigned __int8 *)(a1 + 112)];
    v9 = *(_BYTE *)(a1 + 24);
    *((_BYTE *)v7 + 28) = v9;
    *((_BYTE *)v7 + 27) = v8;
    if ( (unsigned __int8)v8 > 0x40u || v9 >= 0x41u )
      goto LABEL_15;
  }
  if ( *(_BYTE *)(a1 + 112) && !dword_10055F6C0[*(unsigned __int8 *)(a1 + 112)] && !(unsigned int)sub_10017A81C(v7, a2) )
  {
LABEL_15:
    sub_1000EB3E0(v7, v6);
    return 0;
  }
  if ( (_DWORD)a2 )
    arc4random_buf(v7 + 4, *((unsigned __int8 *)v7 + 27));
  return v7;
}
