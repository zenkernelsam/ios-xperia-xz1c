// -[DLWURLProtocol nwErrorToNSError:fallbackCode:] @ 0x1000ca5e0
id __cdecl -[DLWURLProtocol nwErrorToNSError:fallbackCode:](DLWURLProtocol *self, SEL a2, id a3, signed __int64 a4)
{
  NSObject *v5; // x0
  NSObject *v6; // x19
  int error_code; // w20
  nw_error_domain_t error_domain; // w0
  id *v9; // x8
  NSError *v10; // x20
  __CFString *v11; // x21

  v5 = (NSObject *)objc_retain(a3);
  v6 = v5;
  if ( v5 )
  {
    error_code = nw_error_get_error_code(v5);
    error_domain = nw_error_get_error_domain(v6);
    if ( error_domain == nw_error_domain_posix )
    {
      v9 = (id *)&NSPOSIXErrorDomain;
    }
    else
    {
      if ( error_domain != nw_error_domain_tls )
      {
        v11 = CFSTR("nw_error_domain_dns");
        goto LABEL_9;
      }
      v9 = (id *)&NSOSStatusErrorDomain;
    }
    v11 = (__CFString *)objc_retain(*v9);
LABEL_9:
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              v11,
              error_code,
              0));
    objc_release(v11);
    goto LABEL_10;
  }
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSError errorWithDomain:code:userInfo:](
            &OBJC_CLASS___NSError,
            "errorWithDomain:code:userInfo:",
            CFSTR("DLWURLProtocol"),
            a4,
            0));
LABEL_10:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
