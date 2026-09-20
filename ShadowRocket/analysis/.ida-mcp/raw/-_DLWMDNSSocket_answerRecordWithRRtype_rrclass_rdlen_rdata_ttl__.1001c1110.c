// -[DLWMDNSSocket answerRecordWithRRtype:rrclass:rdlen:rdata:ttl:] @ 0x1001c1110
id __cdecl -[DLWMDNSSocket answerRecordWithRRtype:rrclass:rdlen:rdata:ttl:](
        DLWMDNSSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4,
        unsigned __int16 a5,
        const void *a6,
        unsigned int a7)
{
  unsigned int v9; // w20
  unsigned int v11; // w24
  void *v12; // x21
  unsigned int v14; // [xsp+8h] [xbp-38h] BYREF
  __int16 v15; // [xsp+Eh] [xbp-32h] BYREF

  v9 = a5;
  v11 = a3;
  v12 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableData, a2);
  v15 = 3264;
  objc_msgSend(v12, "appendBytes:length:", &v15, 2);
  v15 = __rev16(v11);
  objc_msgSend(v12, "appendBytes:length:", &v15, 2);
  v15 = __rev16(a4 & 0x7FFF);
  objc_msgSend(v12, "appendBytes:length:", &v15, 2);
  v14 = bswap32(a7);
  objc_msgSend(v12, "appendBytes:length:", &v14, 4);
  v15 = __rev16(v9);
  objc_msgSend(v12, "appendBytes:length:", &v15, 2);
  objc_msgSend(v12, "appendBytes:length:", a6, v9);
  return objc_autoreleaseReturnValue(v12);
}
