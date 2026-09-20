// _tailscale_client_process_register_response @ 0x1003a5e84
__int64 __fastcall tailscale_client_process_register_response(__int64 a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  __int64 v3; // x19

  v3 = 4294967294LL;
  if ( a1 )
  {
    if ( a2 )
    {
      if ( a3 )
      {
        v3 = control_process_register_response(*(char **)(a1 + 8), a2, a3);
        if ( (v3 & 0x80000000) != 0 )
        {
          v3 = 4294967292LL;
          sub_1003A5CE4(a1, 4294967292LL, "control register response parse error");
        }
      }
    }
  }
  return v3;
}
