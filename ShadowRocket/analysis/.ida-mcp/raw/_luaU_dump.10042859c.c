// _luaU_dump @ 0x10042859c
__int64 __fastcall luaU_dump(__int64 a1, __int64 a2, __int64 (*a3)(void), __int64 a4, int a5)
{
  _QWORD v10[3]; // [xsp+8h] [xbp-58h] BYREF
  int v11; // [xsp+20h] [xbp-40h]
  unsigned int v12; // [xsp+24h] [xbp-3Ch]
  __int64 v13; // [xsp+28h] [xbp-38h] BYREF

  v10[0] = a1;
  v10[1] = a3;
  v10[2] = a4;
  v11 = a5;
  v12 = a3();
  LOBYTE(v13) = 83;
  if ( !v12 )
  {
    v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
    LOBYTE(v13) = 0;
    if ( !v12 )
    {
      v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
      if ( !v12 )
      {
        v12 = ((__int64 (__fastcall *)(__int64, const char *, __int64, __int64))a3)(a1, "\x19\x93\r\n\x1A\n", 6, a4);
        LOBYTE(v13) = 4;
        if ( !v12 )
        {
          v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
          LOBYTE(v13) = 8;
          if ( !v12 )
          {
            v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
            LOBYTE(v13) = 4;
            if ( !v12 )
            {
              v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
              LOBYTE(v13) = 8;
              if ( !v12 )
              {
                v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
                LOBYTE(v13) = 8;
                if ( !v12 )
                {
                  v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
                  v13 = 22136;
                  if ( !v12 )
                  {
                    v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 8, a4);
                    v13 = 0x4077280000000000LL;
                    if ( !v12 )
                    {
                      v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 8, a4);
                      LOBYTE(v13) = *(_DWORD *)(a2 + 16);
                      if ( !v12 )
                        v12 = ((__int64 (__fastcall *)(__int64, __int64 *, __int64, __int64))a3)(a1, &v13, 1, a4);
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  sub_100428794(a2, 0, v10);
  return v12;
}
