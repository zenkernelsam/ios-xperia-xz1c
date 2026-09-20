// _tailscale_client_stop @ 0x1003a4ef0
__int64 __fastcall tailscale_client_stop(__int64 result)
{
  __int64 v1; // x19
  _DWORD *v2; // x20
  int v3; // w8
  __int64 v4; // x22
  void (__fastcall **v5)(__int64, _QWORD, _QWORD); // x23
  _BYTE *v6; // x24

  if ( result )
  {
    v1 = result;
    v2 = (_DWORD *)(result + 535692);
    v3 = *(_DWORD *)(result + 535888);
    if ( v3 >= 1 )
    {
      v4 = 0;
      v5 = (void (__fastcall **)(__int64, _QWORD, _QWORD))(result + 543168);
      v6 = (_BYTE *)(result + 535706);
      do
      {
        if ( *v6 == 1 )
        {
          if ( *v5 )
          {
            (*v5)(v1, *(_QWORD *)(v1 + 543232), *(unsigned int *)(v6 - 10));
            *v6 = 0;
            v3 = v2[49];
          }
        }
        ++v4;
        v6 += 12;
      }
      while ( v4 < v3 );
    }
    v2[49] = 0;
    *v2 = -1;
    *(_DWORD *)(v1 + 527760) = 0;
    tailscale_client_clear_wg_peers(v1);
    control_logout(*(_QWORD *)(v1 + 8));
    return sub_1003A4E0C(v1, 0, 0);
  }
  return result;
}
