// sub_10036A9E0 @ 0x10036a9e0
__int64 __fastcall sub_10036A9E0(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        unsigned __int64 a7,
        int a8)
{
  __int64 v9; // [xsp+30h] [xbp-1C0h]
  __int64 v10; // [xsp+48h] [xbp-1A8h]
  char v11; // [xsp+50h] [xbp-1A0h]
  unsigned __int64 v12; // [xsp+60h] [xbp-190h]
  __int64 v13; // [xsp+70h] [xbp-180h]
  __int64 v14; // [xsp+78h] [xbp-178h]
  __int64 v15; // [xsp+90h] [xbp-160h]
  __int64 v16; // [xsp+A0h] [xbp-150h] BYREF
  __int64 v17; // [xsp+B0h] [xbp-140h] BYREF
  __int128 v18; // [xsp+C0h] [xbp-130h]
  _QWORD v19[2]; // [xsp+D0h] [xbp-120h] BYREF
  __int128 v20; // [xsp+E0h] [xbp-110h]
  __int64 v21; // [xsp+F8h] [xbp-F8h]
  __int64 v22; // [xsp+100h] [xbp-F0h]
  int v23; // [xsp+108h] [xbp-E8h]
  _BYTE v24[16]; // [xsp+118h] [xbp-D8h] BYREF
  __int64 v25; // [xsp+128h] [xbp-C8h]
  __int64 v26; // [xsp+130h] [xbp-C0h] BYREF
  __int128 v27; // [xsp+140h] [xbp-B0h]
  _QWORD v28[2]; // [xsp+150h] [xbp-A0h] BYREF
  __int128 v29; // [xsp+160h] [xbp-90h]
  __int128 v30; // [xsp+178h] [xbp-78h] BYREF
  __int128 v31; // [xsp+188h] [xbp-68h] BYREF
  int v32; // [xsp+19Ch] [xbp-54h]
  unsigned __int64 v33; // [xsp+1A0h] [xbp-50h]
  __int64 v34; // [xsp+1A8h] [xbp-48h]
  __int64 v35; // [xsp+1B0h] [xbp-40h]
  __int64 v36; // [xsp+1B8h] [xbp-38h]
  __int64 v37; // [xsp+1C0h] [xbp-30h]
  __int64 v38; // [xsp+1C8h] [xbp-28h]
  __int64 v39; // [xsp+1D0h] [xbp-20h]
  unsigned int v40; // [xsp+1DCh] [xbp-14h]

  v39 = a1;
  v38 = a2;
  v37 = a3;
  v36 = a4;
  v35 = a5;
  v34 = a6;
  v33 = a7;
  v32 = a8;
  sub_1002799A0(&v31, a2, a3);
  sub_1002799A0(&v30, v36, v35);
  if ( *(_WORD *)(*(_QWORD *)(v39 + 48) + 208LL) && (int)sub_1003673C8(v39) >= 772 )
  {
    if ( (sub_10032BB18(*(_QWORD *)(v39 + 48) + 386LL) & 1) != 0 )
    {
      sub_1002C974C(16, 0, 284, "/Users/liguangming/Workspace/cocoa/boringssl/boringssl-master/ssl/t1_enc.cc", 211);
      return 0;
    }
    else
    {
      if ( !v32 )
      {
        v34 = 0;
        v33 = 0;
      }
      v15 = v39;
      v29 = v31;
      sub_100337204(v28, *(_QWORD *)(v39 + 48) + 386LL);
      v27 = v30;
      sub_1002799A0(&v26, v34, v33);
      return (unsigned int)sub_10037426C(v15, v29, *((_QWORD *)&v29 + 1), v28[0], v28[1], v27, *((_QWORD *)&v27 + 1));
    }
  }
  else if ( !(unsigned int)sub_100358E70(v39) || (unsigned int)sub_10035F110(v39) )
  {
    v25 = 64;
    if ( v32 )
    {
      if ( v33 >= 0x10000 )
      {
        sub_1002C974C(16, 0, 69, "/Users/liguangming/Workspace/cocoa/boringssl/boringssl-master/ssl/t1_enc.cc", 232);
        return 0;
      }
      v25 += v33 + 2;
    }
    sub_1002D1EC4();
    if ( (sub_1002D237C(v24, v25) & 1) != 0 )
    {
      v14 = sub_100253984(v24);
      sub_10024D828(v14, *(_QWORD *)(v39 + 48) + 48LL, 32);
      v13 = sub_100253984(v24);
      sub_10024D828(v13 + 32, *(_QWORD *)(v39 + 48) + 16LL, 32);
      if ( v32 )
      {
        v12 = v33 >> 8;
        *(_BYTE *)sub_10030FF9C(v24, 64) = v12;
        v11 = v33;
        *(_BYTE *)sub_10030FF9C(v24, 65) = v11;
        v10 = sub_100253984(v24);
        sub_10024D828(v10 + 66, v34, v33);
      }
      v22 = sub_100365564(v39);
      v21 = sub_100362EA8(v22);
      v9 = v21;
      v20 = v31;
      sub_100337204(v19, v22 + 10);
      v18 = v30;
      sub_1002C6918(&v17, v24);
      sub_1002CF19C(&v16);
      v40 = sub_100369E40(v9, v20, *((_QWORD *)&v20 + 1), v19[0], v19[1], v18, *((_QWORD *)&v18 + 1));
      v23 = 1;
    }
    else
    {
      v40 = 0;
      v23 = 1;
    }
    sub_1002D2324(v24);
  }
  else
  {
    sub_1002C974C(16, 0, 284, "/Users/liguangming/Workspace/cocoa/boringssl/boringssl-master/ssl/t1_enc.cc", 225);
    return 0;
  }
  return v40;
}
