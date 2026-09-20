// _host_statistics @ 0x10052d5e4
// attributes: thunk
kern_return_t __cdecl host_statistics(
        host_t host_priv,
        host_flavor_t flavor,
        host_info_t host_info_out,
        mach_msg_type_number_t *host_info_outCnt)
{
  return _host_statistics(host_priv, flavor, host_info_out, host_info_outCnt);
}
