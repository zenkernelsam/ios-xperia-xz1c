// _ssh_hmac_update @ 0x1003fe528
__int64 __fastcall ssh_hmac_update(__int64 result, __int64 a2, __int64 a3)
{
  if ( result )
  {
    if ( *(_DWORD *)(result + 8) )
    {
      return sub_100391C04(result + 12, a2, a3);
    }
    else
    {
      result = *(_QWORD *)result;
      if ( result )
        return sub_10027194C(result, a2, a3);
    }
  }
  return result;
}
