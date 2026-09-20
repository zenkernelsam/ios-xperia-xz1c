// sub_10017B63C @ 0x10017b63c
__int64 __fastcall sub_10017B63C(__int64 *a1, __int64 a2)
{
  __int64 v2; // x21
  __int64 v6; // x8
  __int64 v7; // x8

  v2 = a1[2];
  if ( !*(_BYTE *)(v2 + 112) )
    return 1;
  if ( !dword_10055F6C0[*(unsigned __int8 *)(v2 + 112)] )
  {
    if ( *(_BYTE *)(v2 + 112) == 1 )
    {
      sub_1001D9E60(a1[2], *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16));
    }
    else if ( *((_BYTE *)a1 + 24) == 2 || *((_BYTE *)a1 + 25) )
    {
      sub_10017A8E4((int)a1, a1 + 4, *((unsigned __int8 *)a1 + 27));
      sub_10017A670((int)a1, a2);
      if ( *(_BYTE *)(v2 + 117) )
      {
        sub_1000C19F8(a2, 0, 35, 0);
        v6 = *(_QWORD *)(a2 + 32);
        *(_WORD *)v6 = 1;
        *(_OWORD *)(v6 + 2) = *(_OWORD *)(v2 + 118);
        *(_BYTE *)(v6 + 18) = 16;
        *(_OWORD *)(v6 + 19) = *((_OWORD *)a1 + 2);
      }
      else
      {
        sub_1000C1908(a2, a1 + 4, *((unsigned __int8 *)a1 + 27));
      }
      if ( *((_BYTE *)a1 + 25) )
        arc4random_buf(a1 + 4, *((unsigned __int8 *)a1 + 27));
      if ( *(_BYTE *)(v2 + 114) )
      {
        v7 = *a1;
        if ( !*(_DWORD *)(*a1 + 4) )
        {
          *(_DWORD *)(v7 + 4) = 1;
          sub_1000C1908(a2, v7 + 8, 32);
        }
      }
    }
    else
    {
      sub_10017A670((int)a1, a2);
    }
    return 1;
  }
  if ( *((_BYTE *)a1 + 25) )
    return sub_10010FE5C(a1, a2);
  else
    return sub_100110228(a1, a2);
}
