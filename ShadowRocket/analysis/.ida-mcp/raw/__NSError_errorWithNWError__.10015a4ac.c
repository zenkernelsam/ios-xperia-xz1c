// +[NSError errorWithNWError:] @ 0x10015a4ac
NSError *__cdecl +[NSError errorWithNWError:](id a1, SEL a2, id a3)
{
  NSObject *v3; // x19
  __int64 error_domain; // x21
  int error_code; // w20
  id *v6; // x8
  NSString *v7; // x0
  NSString *v8; // x21
  NSString *v9; // x22
  NSDictionary *v10; // x23
  void *v11; // x20
  _BYTE v13[8]; // [xsp+8h] [xbp-48h] BYREF
  NSString *v14; // [xsp+10h] [xbp-40h] BYREF

  v3 = (NSObject *)objc_retain(a3);
  error_domain = nw_error_get_error_domain(v3);
  error_code = nw_error_get_error_code(v3);
  switch ( (_DWORD)error_domain )
  {
    case 3:
      v6 = (id *)&kNWErrorDomainTLS;
      break;
    case 2:
      v6 = (id *)&kNWErrorDomainDNS;
      break;
    case 1:
      v6 = (id *)&kNWErrorDomainPOSIX;
      break;
    default:
      v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), error_domain));
      goto LABEL_9;
  }
  v7 = (NSString *)objc_retain(*v6);
LABEL_9:
  v8 = v7;
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@"),
           v3,
           NSLocalizedDescriptionKey));
  v14 = v9;
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            &v14,
            v13,
            1));
  objc_release(v9);
  v11 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSError), "initWithDomain:code:userInfo:", v8, error_code, v10);
  objc_release(v10);
  objc_release(v8);
  objc_release(v3);
  return (NSError *)objc_autoreleaseReturnValue(v11);
}
