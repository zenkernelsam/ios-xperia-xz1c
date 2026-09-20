// _luaO_chunkid @ 0x10042febc
void *__fastcall luaO_chunkid(char *a1, char *__s, unsigned __int64 a3)
{
  size_t v6; // x0
  size_t v7; // x20
  int v8; // w8
  void *result; // x0
  size_t v10; // x2
  char *v11; // x8
  char *v12; // x0
  char *v13; // x1
  char *v14; // x0
  char *v15; // x21
  char *v16; // x8
  unsigned __int64 v17; // x9
  size_t v18; // x20
  char *v19; // x8

  v6 = strlen(__s);
  v7 = v6;
  v8 = (unsigned __int8)*__s;
  if ( v8 == 64 )
  {
    if ( v6 > a3 )
    {
      a1[2] = 46;
      *(_WORD *)a1 = 11822;
      v10 = a3 - 3;
      v11 = &__s[v6 - a3];
      v12 = a1 + 3;
      v13 = v11 + 4;
      return memcpy(v12, v13, v10);
    }
LABEL_7:
    v13 = __s + 1;
    v12 = a1;
    v10 = v7;
    return memcpy(v12, v13, v10);
  }
  if ( v8 == 61 )
  {
    if ( v6 > a3 )
    {
      result = memcpy(a1, __s + 1, a3 - 1);
      a1[a3 - 1] = 0;
      return result;
    }
    goto LABEL_7;
  }
  v14 = strchr(__s, 10);
  a1[8] = 34;
  *(_QWORD *)a1 = *(_QWORD *)"[string \"";
  v15 = a1 + 9;
  if ( v7 >= a3 - 15 || v14 )
  {
    v17 = v14 - __s;
    if ( !v14 )
      v17 = v7;
    if ( v17 >= a3 - 15 )
      v18 = a3 - 15;
    else
      v18 = v17;
    result = memcpy(v15, __s, v18);
    v19 = &v15[v18];
    *(_WORD *)v19 = 11822;
    v19[2] = 46;
    v16 = &v15[v18 + 3];
  }
  else
  {
    result = memcpy(v15, __s, v7);
    v16 = &v15[v7];
  }
  strcpy(v16, "\"]");
  return result;
}
