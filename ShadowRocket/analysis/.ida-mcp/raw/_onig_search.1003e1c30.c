// _onig_search @ 0x1003e1c30
__int64 __fastcall onig_search(int a1, int a2, int a3, unsigned __int64 a4, unsigned __int64 a5, int a6, int a7)
{
  int v9; // w5
  __int64 v10; // x19
  int __size; // [xsp+8h] [xbp-58h] BYREF
  __int64 v13; // [xsp+10h] [xbp-50h]
  __int64 v14; // [xsp+18h] [xbp-48h]
  __int64 v15; // [xsp+20h] [xbp-40h]
  __int64 v16; // [xsp+28h] [xbp-38h]
  __int64 v17; // [xsp+30h] [xbp-30h]
  int v18; // [xsp+38h] [xbp-28h]
  void *v19; // [xsp+40h] [xbp-20h]
  int v20; // [xsp+48h] [xbp-18h]

  __size = dword_100803118;
  v13 = qword_1007E9F58;
  v14 = qword_100803120;
  v15 = 0;
  v16 = qword_100803130;
  v17 = qword_100803138;
  v18 = 0;
  v19 = 0;
  if ( a5 <= a4 )
    v9 = a3;
  else
    v9 = a5;
  v20 = 0;
  v10 = sub_1003E1CC4(a1, a2, a3, a4, a5, v9, a6, a7, (size_t)&__size);
  if ( v19 )
    free(v19);
  return v10;
}
