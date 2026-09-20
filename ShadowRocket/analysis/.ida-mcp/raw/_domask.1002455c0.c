// _domask @ 0x1002455c0
char *__fastcall domask(char *result, int a2, unsigned int a3)
{
  int v3; // w8
  int v4; // w8
  int v6; // w9
  unsigned int v7; // w10

  if ( !a3 )
    goto LABEL_8;
  v3 = (unsigned int)a2 >> 30 == 2 ? -65536 : -256;
  if ( a2 >= 0 )
    v3 = -16777216;
  if ( v3 != a3 )
  {
    v4 = -32;
    while ( ((a3 >> v4) & 1) == 0 )
    {
      if ( __CFADD__(v4++, 1) )
        return (char *)snprintf(result, 8u, "/%d");
    }
    v6 = v4 + 32;
    while ( v6 != 31 )
    {
      v7 = a3 >> v6++;
      if ( (v7 & 2) == 0 )
        return (char *)snprintf(result, 8u, "&0x%x");
    }
    return (char *)snprintf(result, 8u, "/%d");
  }
  else
  {
LABEL_8:
    *result = 0;
  }
  return result;
}
