// _wireguard_sys_now @ 0x1003a2958
uint64_t wireguard_sys_now()
{
  return wireguard_sys_now_ns() / 0xF4240;
}
