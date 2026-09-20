// +[NETunnelProvider textWithProviderStopReason:] @ 0x100156084 size=0x24
id __cdecl +[NETunnelProvider textWithProviderStopReason:](id a1, SEL a2, signed __int64 a3)
{
  if ( (unsigned __int64)a3 > 0x10 )
    return CFSTR("Unknown");
  else
    return off_10071C888[a3];
}