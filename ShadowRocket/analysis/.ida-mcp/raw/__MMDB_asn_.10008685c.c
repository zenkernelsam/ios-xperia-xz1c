// +[MMDB asn] @ 0x10008685c
id __cdecl +[MMDB asn](id a1, SEL a2)
{
  return objc_msgSend(a1, "mmdbWithName:", CFSTR("GeoLite2-ASN.mmdb"));
}
