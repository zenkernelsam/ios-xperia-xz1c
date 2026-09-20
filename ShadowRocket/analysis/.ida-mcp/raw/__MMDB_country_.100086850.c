// +[MMDB country] @ 0x100086850
id __cdecl +[MMDB country](id a1, SEL a2)
{
  return objc_msgSend(a1, "mmdbWithName:", CFSTR("GeoLite2-Country.mmdb"));
}
