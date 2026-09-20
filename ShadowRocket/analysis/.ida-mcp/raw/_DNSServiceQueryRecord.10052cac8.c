// _DNSServiceQueryRecord @ 0x10052cac8
// attributes: thunk
DNSServiceErrorType __cdecl DNSServiceQueryRecord(
        DNSServiceRef *sdRef,
        DNSServiceFlags flags,
        uint32_t interfaceIndex,
        const char *fullname,
        uint16_t rrtype,
        uint16_t rrclass,
        DNSServiceQueryRecordReply callBack,
        void *context)
{
  return _DNSServiceQueryRecord(sdRef, flags, interfaceIndex, fullname, rrtype, rrclass, callBack, context);
}
