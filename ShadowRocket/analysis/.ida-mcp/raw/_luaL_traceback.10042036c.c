// _luaL_traceback @ 0x10042036c
__int64 __fastcall luaL_traceback(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  int v8; // w21
  __int64 v9; // x8
  int v10; // w23
  int v11; // w26
  int v12; // w0
  unsigned int v13; // w25
  int v14; // w28
  __int64 v15; // x23
  __int64 v16; // x0
  char *v17; // x1
  int v18; // w8
  __int64 v19; // x0
  char *v20; // x1
  int v21; // w0
  int v22; // w0
  _BYTE v24[8]; // [xsp+10h] [xbp-E0h] BYREF
  _BYTE *v25; // [xsp+20h] [xbp-D0h]
  unsigned __int8 *v26; // [xsp+28h] [xbp-C8h]
  int v27; // [xsp+38h] [xbp-B8h]
  char v28; // [xsp+47h] [xbp-A9h]

  v8 = lua_gettop(a1);
  v9 = 1;
  v10 = 1;
  do
  {
    v11 = v10;
    v10 = v9;
    v12 = lua_getstack(a2, v9, v24);
    v9 = (unsigned int)(2 * v10);
  }
  while ( v12 );
  while ( v11 < v10 )
  {
    v13 = (v10 + v11) / 2;
    if ( (unsigned int)lua_getstack(a2, v13, v24) )
      v11 = v13 + 1;
    else
      v10 = (v10 + v11) / 2;
  }
  if ( v10 <= 23 )
    v14 = 0;
  else
    v14 = 12;
  if ( a3 )
    lua_pushfstring(a1, "%s\n");
  lua_pushstring(a1, "stack traceback:");
  if ( (unsigned int)lua_getstack(a2, a4, v24) )
  {
    v15 = (unsigned int)(v10 - 11);
    while ( 1 )
    {
      a4 = (unsigned int)(a4 + 1);
      if ( (_DWORD)a4 != v14 )
        break;
      lua_pushstring(a1, "\n\t...");
      a4 = v15;
LABEL_32:
      if ( !(unsigned int)lua_getstack(a2, a4, v24) )
        goto LABEL_35;
    }
    lua_getinfo(a2, "Slnt", v24);
    lua_pushfstring(a1, "\n\t%s:");
    if ( v27 >= 1 )
      lua_pushfstring(a1, "%d:");
    lua_pushstring(a1, " in ");
    if ( (unsigned int)sub_1004207BC(a1, v24) )
    {
      lua_tolstring(a1, 0xFFFFFFFFLL, 0);
      lua_pushfstring(a1, "function '%s'");
      lua_rotate(a1, 4294967294LL, -1);
      lua_settop(a1, 0xFFFFFFFE);
LABEL_29:
      if ( v28 )
        lua_pushstring(a1, "\n\t(...tail calls...)");
      v21 = lua_gettop(a1);
      lua_concat(a1, (unsigned int)(v21 - v8));
      goto LABEL_32;
    }
    if ( *v25 )
    {
      v16 = a1;
      v17 = "%s '%s'";
LABEL_23:
      lua_pushfstring(v16, v17);
      goto LABEL_29;
    }
    v18 = *v26;
    if ( v18 == 67 )
    {
      v19 = a1;
      v20 = "?";
    }
    else
    {
      if ( v18 != 109 )
      {
        v16 = a1;
        v17 = "function <%s:%d>";
        goto LABEL_23;
      }
      v19 = a1;
      v20 = "main chunk";
    }
    lua_pushstring(v19, v20);
    goto LABEL_29;
  }
LABEL_35:
  v22 = lua_gettop(a1);
  return lua_concat(a1, (unsigned int)(v22 - v8));
}
