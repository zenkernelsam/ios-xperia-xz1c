// _cJSON_ParseWithLengthOpts @ 0x1003934d8
_QWORD *__fastcall cJSON_ParseWithLengthOpts(unsigned __int8 *a1, unsigned __int64 a2, _QWORD *a3, int a4)
{
  unsigned __int64 v6; // x23
  _OWORD *v8; // x0
  _QWORD *v9; // x21
  __int64 v10; // x0
  unsigned __int64 v11; // x9
  unsigned __int64 v12; // x8
  unsigned __int64 v13; // x9
  __int128 v15; // [xsp+0h] [xbp-80h] BYREF
  __int128 v16; // [xsp+10h] [xbp-70h]
  __int128 v17; // [xsp+20h] [xbp-60h]
  void *v18; // [xsp+30h] [xbp-50h]

  v18 = 0;
  v16 = 0u;
  v17 = 0u;
  v15 = 0u;
  qword_100802EE8 = 0;
  qword_100802EF0 = 0;
  if ( !a1 )
    goto LABEL_22;
  v6 = a2;
  if ( !a2 )
    goto LABEL_22;
  *(_QWORD *)&v15 = a1;
  *((_QWORD *)&v15 + 1) = a2;
  v17 = *(_OWORD *)&off_1007E9E20;
  v18 = off_1007E9E30;
  v8 = off_1007E9E20(0x40u);
  if ( !v8 )
  {
    v12 = 0;
LABEL_24:
    v13 = v6 - 1;
    if ( !v6 )
      v13 = 0;
    if ( v12 >= v6 )
      v12 = v13;
    if ( a3 )
      *a3 = &a1[v12];
    v9 = 0;
    qword_100802EE8 = (__int64)a1;
    qword_100802EF0 = v12;
    return v9;
  }
  v9 = v8;
  v8[2] = 0u;
  v8[3] = 0u;
  *v8 = 0u;
  v8[1] = 0u;
  if ( v6 >= 5 && *a1 == 239 && a1[1] == 187 && a1[2] == 191 )
    *(_QWORD *)&v16 = 3;
  v10 = sub_100393A48(&v15);
  if ( !(unsigned int)sub_10039368C(v9, v10) )
    goto LABEL_21;
  if ( a4 )
  {
    v11 = v16;
    if ( (_QWORD)v15 && (unsigned __int64)v16 < *((_QWORD *)&v15 + 1) )
    {
      while ( *(unsigned __int8 *)(v15 + v11) <= 0x20u )
      {
        *(_QWORD *)&v16 = ++v11;
        if ( *((_QWORD *)&v15 + 1) == v11 )
          goto LABEL_18;
      }
      if ( *((_QWORD *)&v15 + 1) != v11 )
        goto LABEL_19;
LABEL_18:
      v11 = *((_QWORD *)&v15 + 1) - 1LL;
      *(_QWORD *)&v16 = *((_QWORD *)&v15 + 1) - 1LL;
    }
LABEL_19:
    if ( v11 >= *((_QWORD *)&v15 + 1) || *(_BYTE *)(v15 + v11) )
    {
LABEL_21:
      cJSON_Delete(v9);
LABEL_22:
      if ( !a1 )
        return 0;
      v6 = *((_QWORD *)&v15 + 1);
      v12 = v16;
      goto LABEL_24;
    }
  }
  if ( a3 )
    *a3 = v15 + v16;
  return v9;
}
