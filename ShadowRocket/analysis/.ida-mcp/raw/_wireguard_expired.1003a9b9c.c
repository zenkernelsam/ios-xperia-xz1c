// _wireguard_expired @ 0x1003a9b9c
bool __fastcall wireguard_expired(__int64 a1, __int64 a2)
{
  return wireguard_sys_now() - a1 >= 1000 * a2;
}
