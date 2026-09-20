// _trie_save @ 0x1004c17f0
__int64 __fastcall trie_save(_QWORD *a1, char *a2)
{
  __int64 v4; // x21
  _QWORD *v5; // x22
  void *v6; // x0
  _QWORD *v7; // x27
  _QWORD *v8; // x23
  _QWORD *v9; // x21
  __int64 v10; // x22
  char *v11; // x9
  char *v12; // x21
  __int64 v13; // x28
  unsigned __int64 v14; // x9
  __int64 v15; // x8
  __int64 v16; // x1
  __int64 v17; // x0
  _QWORD *v18; // x8
  __int64 v19; // x28
  char *v20; // x22
  _QWORD *v21; // x9
  _QWORD *v22; // x8
  bool v23; // zf
  _QWORD *v24; // x19
  __int64 v25; // t1
  void *__p; // [xsp+8h] [xbp-488h] BYREF
  char *v28; // [xsp+10h] [xbp-480h]
  unsigned __int64 v29; // [xsp+18h] [xbp-478h] BYREF
  __int64 (__fastcall **v30)(); // [xsp+20h] [xbp-470h] BYREF
  _BYTE v31[408]; // [xsp+28h] [xbp-468h] BYREF
  std::ios_base v32; // [xsp+1C0h] [xbp-2D0h] BYREF
  __int64 v33; // [xsp+248h] [xbp-248h]
  int v34; // [xsp+250h] [xbp-240h]
  _QWORD v35[12]; // [xsp+258h] [xbp-238h] BYREF
  __int128 v36; // [xsp+3B8h] [xbp-D8h]
  __int128 v37; // [xsp+3C8h] [xbp-C8h]
  __int128 v38; // [xsp+3D8h] [xbp-B8h]

  v4 = *a1;
  v5 = (_QWORD *)(*a1 + 24LL);
  LODWORD(v30) = *v5;
  sub_1004C47B4(v4 + 8, "*SIZE", &v30);
  LODWORD(v30) = a1[4];
  sub_1004C47B4(v4 + 8, "*MAX_LEN", &v30);
  LODWORD(v30) = a1[3];
  sub_1004C47B4(v4 + 8, "*MIN_LEN", &v30);
  __p = 0;
  v28 = 0;
  v29 = 0;
  v6 = (void *)sub_1004C1CA4(&__p, *v5);
  v7 = *(_QWORD **)(v4 + 8);
  v8 = (_QWORD *)(v4 + 16);
  if ( v7 == (_QWORD *)(v4 + 16) )
  {
    v12 = v28;
  }
  else
  {
    do
    {
      v9 = v7 + 4;
      if ( *((char *)v7 + 55) < 0 )
        v9 = (_QWORD *)*v9;
      v10 = v7[7];
      v11 = v28;
      if ( (unsigned __int64)v28 >= v29 )
      {
        v13 = (v28 - (_BYTE *)__p) >> 4;
        v14 = v13 + 1;
        if ( (unsigned __int64)(v13 + 1) >> 60 )
          sub_100171478(v6);
        v15 = v29 - (_QWORD)__p;
        if ( (__int64)(v29 - (_QWORD)__p) >> 3 > v14 )
          v14 = v15 >> 3;
        if ( (unsigned __int64)v15 >= 0x7FFFFFFFFFFFFFF0LL )
          v16 = 0xFFFFFFFFFFFFFFFLL;
        else
          v16 = v14;
        if ( v16 )
          v17 = sub_1001717B0(&v29);
        else
          v17 = 0;
        v18 = (_QWORD *)(v17 + 16 * v13);
        v19 = v17 + 16 * v16;
        *v18 = v9;
        v18[1] = v10;
        v12 = (char *)(v18 + 2);
        v20 = (char *)v18 - (v28 - (_BYTE *)__p);
        memcpy(v20, __p, v28 - (_BYTE *)__p);
        v6 = __p;
        __p = v20;
        v28 = v12;
        v29 = v19;
        if ( v6 )
          operator delete(v6);
      }
      else
      {
        *(_QWORD *)v28 = v9;
        *((_QWORD *)v11 + 1) = v10;
        v12 = v11 + 16;
      }
      v28 = v12;
      v21 = (_QWORD *)v7[1];
      if ( v21 )
      {
        do
        {
          v22 = v21;
          v21 = (_QWORD *)*v21;
        }
        while ( v21 );
      }
      else
      {
        do
        {
          v22 = (_QWORD *)v7[2];
          v23 = *v22 == (_QWORD)v7;
          v7 = v22;
        }
        while ( !v23 );
      }
      v7 = v22;
    }
    while ( v22 != v8 );
  }
  memset(&v35[5], 0, 24);
  v35[2] = 0;
  v35[0] = &off_100734D08;
  v35[1] = 0;
  v35[8] = &off_100734D38;
  memset(&v35[9], 0, 24);
  v36 = 0u;
  v37 = 0u;
  v38 = 0u;
  sub_1004C1D30(v35, __p, v12, 1);
  v32.__loc_ = 0;
  v30 = (__int64 (__fastcall **)())&off_100734BB8;
  v32.__vftable = (std::ios_base_vtbl *)&off_100734BE0;
  std::ios_base::init(&v32, v31);
  v33 = 0;
  v34 = -1;
  v30 = off_100734B48;
  v32.__vftable = (std::ios_base_vtbl *)off_100734B70;
  sub_1004C3EA8(v31);
  if ( !sub_1004C3D78((int)v31, a2) )
    std::ios_base::clear((std::ios_base *)&v31[(_QWORD)*(v30 - 3) - 8], *(_DWORD *)&v31[(_QWORD)*(v30 - 3) + 24] | 4);
  sub_1004C1E14(v35, &v30);
  if ( !sub_1004C2788(v31) )
    std::ios_base::clear((std::ios_base *)&v31[(_QWORD)*(v30 - 3) - 8], *(_DWORD *)&v31[(_QWORD)*(v30 - 3) + 24] | 4);
  v30 = off_100734B48;
  v32.__vftable = (std::ios_base_vtbl *)off_100734B70;
  sub_1004C26FC(v31);
  std::ostream::~ostream(&v30, off_100734B88);
  std::ios::~ios(&v32);
  sub_1004C497C(v35);
  v28 = (char *)__p;
  v24 = (_QWORD *)*a1;
  v25 = v24[2];
  v24 += 2;
  sub_1004C3488(v24 - 1, v25);
  *v24 = 0;
  v24[1] = 0;
  *(v24 - 1) = v24;
  if ( __p )
  {
    v28 = (char *)__p;
    operator delete(__p);
  }
  return 0;
}
