// _masque_h2_send_ip @ 0x10044834c
__int64 __fastcall masque_h2_send_ip(__int64 a1, const void *a2, size_t a3)
{
  __int64 result; // x0
  __int64 v5; // x0

  result = 4294967294LL;
  if ( a1 && a2 && a3 && *(_QWORD *)(a1 + 528) )
  {
    if ( *(_QWORD *)(a1 + 568) )
    {
      return 4294967287LL;
    }
    else
    {
      v5 = masque_capsule_encode(*(_QWORD *)(a1 + 968), *(_QWORD *)(a1 + 976), 0, a2, a3);
      if ( v5 )
      {
        *(_QWORD *)(a1 + 568) = v5;
        *(_QWORD *)(a1 + 576) = 0;
        if ( (unsigned int)nghttp2_session_resume_data(*(_QWORD *)(a1 + 528), *(unsigned int *)(a1 + 536))
          || (unsigned int)nghttp2_session_send(*(_QWORD **)(a1 + 528)) )
        {
          *(_QWORD *)(a1 + 568) = 0;
          return 4294967290LL;
        }
        else
        {
          return sub_1004483F0(a1);
        }
      }
      else
      {
        return 4294967294LL;
      }
    }
  }
  return result;
}
