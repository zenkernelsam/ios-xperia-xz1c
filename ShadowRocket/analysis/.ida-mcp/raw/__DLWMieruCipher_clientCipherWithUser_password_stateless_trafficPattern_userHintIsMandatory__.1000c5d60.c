// +[DLWMieruCipher clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:] @ 0x1000c5d60
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWMieruCipher clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        bool a5,
        id a6,
        bool a7)
{
  _BOOL8 v7; // x19
  _BOOL8 v8; // x22
  id v12; // x21
  __CFString *v13; // x26
  void *v14; // x20
  NSDate *v15; // x25
  void *v16; // x27
  void *v17; // x23
  id v18; // x0
  void *v19; // x25
  const __CFString *v20; // x2
  void *v21; // x24

  v7 = a7;
  v8 = a5;
  v12 = objc_retain(a6);
  v13 = (__CFString *)objc_retain(a3);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "hashedPasswordWithUser:password:", v13, a4));
  v15 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "timeSaltsAtDate:", v15));
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", 1));
  objc_release(v16);
  objc_release(v15);
  v18 = objc_alloc_init((Class)a1);
  v19 = v18;
  if ( v13 )
    v20 = v13;
  else
    v20 = &stru_100735290;
  objc_msgSend(v18, "setUserName:", v20);
  objc_release(v13);
  v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "deriveKeyWithHashedPassword:salt:", v14, v17));
  objc_msgSend(v19, "setKey:", v21);
  objc_release(v21);
  objc_msgSend(v19, "setStateless:", v8);
  objc_msgSend(v19, "setImplicitNonceMode:", (unsigned int)v8 ^ 1);
  objc_msgSend(v19, "setTrafficPattern:", v12);
  objc_release(v12);
  objc_msgSend(v19, "setUserHintIsMandatory:", v7);
  objc_release(v17);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v19);
}
