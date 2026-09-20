// _cJSON_Delete @ 0x1003933f4
void __fastcall cJSON_Delete(_QWORD *a1)
{
  _QWORD *v1; // x19
  _QWORD *v2; // x20
  int v3; // w8
  void *v4; // x0
  void *v5; // x0

  if ( a1 )
  {
    v1 = a1;
    do
    {
      v2 = v1;
      v1 = (_QWORD *)*v1;
      v3 = *((_DWORD *)v2 + 6);
      if ( (v3 & 0x100) == 0 && v2[2] )
      {
        cJSON_Delete();
        v3 = *((_DWORD *)v2 + 6);
      }
      if ( (v3 & 0x100) == 0 )
      {
        v4 = (void *)v2[4];
        if ( v4 )
        {
          ((void (__cdecl *)(void *))off_1007E9E28)(v4);
          v2[4] = 0;
          v3 = *((_DWORD *)v2 + 6);
        }
      }
      if ( (v3 & 0x200) == 0 )
      {
        v5 = (void *)v2[7];
        if ( v5 )
        {
          ((void (__cdecl *)(void *))off_1007E9E28)(v5);
          v2[7] = 0;
        }
      }
      ((void (__cdecl *)(void *))off_1007E9E28)(v2);
    }
    while ( v1 );
  }
}
