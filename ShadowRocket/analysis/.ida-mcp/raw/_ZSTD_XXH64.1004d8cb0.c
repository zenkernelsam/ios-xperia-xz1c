// _ZSTD_XXH64 @ 0x1004d8cb0
__int64 __fastcall ZSTD_XXH64(_QWORD *a1, unsigned __int64 a2, unsigned __int64 a3)
{
  _QWORD *v4; // x1
  unsigned __int64 v5; // x11
  unsigned __int64 v6; // x12
  unsigned __int64 v7; // x13
  unsigned __int64 v8; // x14
  __int64 v9; // x16
  __int64 v10; // x15
  __int64 v11; // x0
  __int64 v12; // x17
  unsigned __int64 v13; // x9

  v4 = a1;
  if ( a1 && a2 >= 0x20 )
  {
    v5 = (unsigned __int64)a1 + a2 - 31;
    v6 = a3 + 0x60EA27EEADC0B5D6LL;
    v7 = a3 - 0x3D4D51C2D82B14B1LL;
    v8 = a3 + 0x61C8864E7A143579LL;
    do
    {
      v9 = __ROR8__(v6 - 0x3D4D51C2D82B14B1LL * *v4, 33);
      v6 = 0x9E3779B185EBCA87LL * v9;
      v10 = __ROR8__(v7 - 0x3D4D51C2D82B14B1LL * v4[1], 33);
      v7 = 0x9E3779B185EBCA87LL * v10;
      v11 = __ROR8__(a3 - 0x3D4D51C2D82B14B1LL * v4[2], 33);
      a3 = 0x9E3779B185EBCA87LL * v11;
      v12 = __ROR8__(v8 - 0x3D4D51C2D82B14B1LL * v4[3], 33);
      v8 = 0x9E3779B185EBCA87LL * v12;
      v4 += 4;
    }
    while ( (unsigned __int64)v4 < v5 );
    v13 = 0x9E3779B185EBCA87LL
        * ((0x9E3779B185EBCA87LL
          * ((0x9E3779B185EBCA87LL
            * ((0x9E3779B185EBCA87LL
              * ((__ROR8__(v7, 57) + __ROR8__(v6, 63) + __ROR8__(a3, 52) + __ROR8__(v8, 46))
               ^ (0x9E3779B185EBCA87LL * __ROR8__(0xDEF35B010F796CA9LL * v9, 33)))
              - 0x7A1435883D4D519DLL)
             ^ (0x9E3779B185EBCA87LL * __ROR8__(0xDEF35B010F796CA9LL * v10, 33)))
            - 0x7A1435883D4D519DLL)
           ^ (0x9E3779B185EBCA87LL * __ROR8__(0xDEF35B010F796CA9LL * v11, 33)))
          - 0x7A1435883D4D519DLL)
         ^ (0x9E3779B185EBCA87LL * __ROR8__(0xDEF35B010F796CA9LL * v12, 33)))
        - 0x7A1435883D4D519DLL;
  }
  else
  {
    v13 = a3 + 0x27D4EB2F165667C5LL;
  }
  return sub_1004D90D8(v13 + a2);
}
