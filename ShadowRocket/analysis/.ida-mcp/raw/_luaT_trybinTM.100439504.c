// _luaT_trybinTM @ 0x100439504
__int64 __fastcall luaT_trybinTM(_QWORD *a1, __int64 *a2, _DWORD *a3, _OWORD *a4, unsigned int a5)
{
  __int64 result; // x0
  const char *v10; // x3
  __int64 v11; // x0
  __int64 v12; // [xsp+8h] [xbp-28h] BYREF

  result = luaT_callbinTM(a1, a2, a3, a4, a5);
  if ( !(_DWORD)result )
  {
    if ( a5 - 13 < 5 || a5 == 19 )
    {
      if ( *((_DWORD *)a2 + 2) == 3 )
      {
        v12 = *a2;
LABEL_9:
        if ( a3[2] == 3 )
        {
          v12 = *(_QWORD *)a3;
LABEL_13:
          luaG_tointerror((__int64)a1, a2);
          goto LABEL_14;
        }
        if ( (unsigned int)luaV_tonumber_(a3, &v12) )
          goto LABEL_13;
LABEL_12:
        v10 = "perform bitwise operation on";
LABEL_15:
        v11 = luaG_opinterror((__int64)a1, (__int64)a2, (__int64)a3, v10);
        return luaT_callorderTM(v11);
      }
    }
    else
    {
      if ( a5 != 22 )
      {
LABEL_14:
        v10 = "perform arithmetic on";
        goto LABEL_15;
      }
      luaG_concaterror((__int64)a1, (__int64)a2, (__int64)a3);
    }
    if ( !(unsigned int)luaV_tonumber_(a2, &v12) )
      goto LABEL_12;
    goto LABEL_9;
  }
  return result;
}
