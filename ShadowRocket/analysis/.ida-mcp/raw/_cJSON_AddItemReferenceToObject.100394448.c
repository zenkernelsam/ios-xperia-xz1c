// _cJSON_AddItemReferenceToObject @ 0x100394448
__int64 __fastcall cJSON_AddItemReferenceToObject(__int64 a1, __int64 a2, _OWORD *a3)
{
  _OWORD *v6; // x0
  _OWORD *v7; // x2
  __int128 v8; // q1
  __int128 v9; // q2
  __int128 v10; // q3

  if ( !a1 || !a2 )
    return 0;
  if ( a3 )
  {
    v6 = off_1007E9E20(0x40u);
    v7 = v6;
    if ( v6 )
    {
      v6[2] = 0u;
      v6[3] = 0u;
      *v6 = 0u;
      v6[1] = 0u;
      v8 = a3[1];
      v9 = a3[2];
      v10 = a3[3];
      *v6 = *a3;
      v6[1] = v8;
      v6[2] = v9;
      v6[3] = v10;
      *((_QWORD *)v6 + 7) = 0;
      *((_DWORD *)v6 + 6) |= 0x100u;
      *(_QWORD *)v6 = 0;
      *((_QWORD *)v6 + 1) = 0;
    }
  }
  else
  {
    v7 = 0;
  }
  return sub_1003943A0(a1, a2, v7, 0);
}
