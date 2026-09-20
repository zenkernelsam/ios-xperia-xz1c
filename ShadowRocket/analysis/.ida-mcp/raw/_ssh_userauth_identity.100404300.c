// _ssh_userauth_identity @ 0x100404300
__int64 __fastcall ssh_userauth_identity(__int64 a1, __int64 a2, __int64 a3)
{
  if ( a3 )
    return sub_100403C2C(a1, a2, 0, 0, 0, 0, 0, a3);
  else
    return 0xFFFFFFFFLL;
}
