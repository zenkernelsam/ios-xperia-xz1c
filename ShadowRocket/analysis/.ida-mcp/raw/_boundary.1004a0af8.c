// _boundary @ 0x1004a0af8
char *__fastcall boundary(char *a1)
{
  unsigned int v2; // w0
  int v3; // w21
  int v4; // w0
  char *result; // x0
  char __s2[2]; // [xsp+Ch] [xbp-34h] BYREF
  char v7; // [xsp+Eh] [xbp-32h]

  v7 = 0;
  *(_WORD *)__s2 = 0;
  v2 = time(0);
  srand(v2);
  v3 = 32;
  do
  {
    v4 = rand();
    __sprintf_chk(__s2, 0, 3u, "%c", aAbcdefghijklmn_4[v4 % 62]);
    result = strcat(a1, __s2);
    --v3;
  }
  while ( v3 );
  return result;
}
