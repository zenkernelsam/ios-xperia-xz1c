// _OpenSSLCertVerifyStackX509 @ 0x1002318cc
bool __fastcall OpenSSLCertVerifyStackX509(
        __int64 a1,
        _BOOL8 a2,
        UInt8 **a3,
        OSStatus *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        int a17,
        int a18,
        SecTrustRef a19,
        const char *a20,
        CFErrorRef a21,
        __int64 a22,
        __int64 a23,
        __int64 a24)
{
  _BOOL8 v24; // x20
  __int64 v28; // x0
  __int64 v29; // x0
  __int64 v30; // x22
  __int64 v31; // x23
  __int64 v32; // x24
  __int64 v33; // x0
  bool v34; // zf
  bool v35; // zf
  __int64 v37; // x23
  __int64 v38; // x0
  NSString *v39; // x21
  __CFString *v40; // x22
  __int64 v41; // x21
  __int64 v42; // x0
  int v43; // w0
  UInt8 *v45; // x0
  const __CFData *v46; // x27
  SecCertificateRef v47; // x0
  SecCertificateRef v48; // x28
  SecPolicyRef SSL; // x28
  OSStatus v50; // w0
  SecTrustRef v51; // x0
  Boolean v52; // w8
  char v53; // w27
  __int64 v54; // x0
  NSData *v55; // x21
  UInt8 *v56; // x0
  OSStatus v57; // w0
  int v58; // w8
  SecTrustRef v59; // x0
  OSStatus v60; // w0
  const char *v63; // x0
  const char *v64; // x21
  unsigned int v65; // w23
  __int64 v66; // x0
  unsigned __int64 v67; // x25
  __int64 v68; // x26
  __int64 v69; // x21
  __int64 v70; // x0
  __int64 v71; // x28
  __int64 v72; // x0
  unsigned __int64 v73; // x27
  __int64 v74; // x21
  bool v75; // w22
  __int64 v76; // x0
  __int64 v77; // x24
  int v78; // w8
  const char *v79; // x25
  int v80; // w0
  unsigned int v81; // w24
  size_t v82; // x0
  const void *v83; // x25
  __int64 v84; // x0
  __int64 v85; // x21
  __int64 v86; // x0
  __int64 v87; // x24
  __int64 v88; // x0
  __int64 v89; // x0
  __int64 v90; // x24
  int v91; // w21
  int v92; // w28
  const char *v93; // x27
  char v94; // w24
  size_t v95; // x0
  __SecPolicy *v96; // [xsp+0h] [xbp-D0h]
  __CFString *v97; // [xsp+8h] [xbp-C8h]
  __int64 v98; // [xsp+10h] [xbp-C0h]
  bool v99; // [xsp+1Ch] [xbp-B4h]
  char *__s; // [xsp+30h] [xbp-A0h]
  NSMutableArray *certificates; // [xsp+38h] [xbp-98h]
  SecTrustResultType result; // [xsp+44h] [xbp-8Ch] BYREF
  SecTrustRef trust; // [xsp+48h] [xbp-88h] BYREF
  const char *v104; // [xsp+50h] [xbp-80h] BYREF
  UInt8 *bytes[4]; // [xsp+58h] [xbp-78h] BYREF

  v24 = a2;
  if ( !a2 )
    return v24;
  v28 = sub_1002EBC68(a2);
  if ( !v28 )
    return 0;
  if ( a3 )
  {
    v29 = sub_1002EBC68(v24);
    LODWORD(v104) = 0;
    if ( !v29 )
    {
LABEL_18:
      v24 = 0;
      *a4 = -67808;
      return v24;
    }
    v30 = v29;
    v31 = 0;
    while ( 1 )
    {
      v32 = sub_1002EBD10(v24, v31);
      v33 = sub_100268794();
      sub_1003075C8(v32, v33, bytes, &v104);
      if ( (_DWORD)v104 == 32 )
      {
        v34 = bytes[0] == *a3 && bytes[1] == a3[1];
        v35 = v34 && bytes[2] == a3[2];
        if ( v35 && bytes[3] == a3[3] )
          return 1;
      }
      if ( v30 == ++v31 )
        goto LABEL_18;
    }
  }
  v37 = v28;
  if ( !(unsigned int)sub_10035D0D4(a1) )
    return 1;
  v38 = sub_10035E0F0(a1, 0);
  if ( v38 )
  {
    v39 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v38));
    v40 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v39, "lowercaseString"));
    objc_release(v39);
  }
  else
  {
    v40 = 0;
  }
  certificates = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", v37));
  v41 = 0;
  trust = 0;
  result = kSecTrustResultInvalid;
  do
  {
    v42 = sub_1002EBD10(v24, v41);
    bytes[0] = 0;
    v43 = sub_10030B160(v42, bytes);
    if ( v43 < 1 || bytes[0] == 0 )
    {
      if ( !bytes[0] )
        goto LABEL_39;
      v45 = bytes[0];
    }
    else
    {
      v46 = CFDataCreateWithBytesNoCopy(kCFAllocatorDefault, bytes[0], (unsigned int)v43, kCFAllocatorNull);
      v47 = SecCertificateCreateWithData(kCFAllocatorDefault, v46);
      if ( v47 )
      {
        v48 = v47;
        -[NSMutableArray addObject:](certificates, "addObject:", v47);
        objc_release(v48);
      }
      if ( v46 )
        CFRelease(v46);
      v45 = bytes[0];
    }
    sub_1002DC00C(v45);
LABEL_39:
    ++v41;
  }
  while ( v37 != v41 );
  SSL = SecPolicyCreateSSL(1u, v40);
  v50 = SecTrustCreateWithCertificates(certificates, SSL, &trust);
  *a4 = v50;
  if ( v50 )
    goto LABEL_41;
  v52 = 0;
  v53 = 1;
  while ( 1 )
  {
    SecTrustSetNetworkFetchAllowed(trust, v52);
    if ( (v53 & 1) != 0 && (unsigned int)sub_10035F3C4(a1) == 1 )
    {
      bytes[0] = 0;
      v54 = sub_10035F4B0(a1, bytes);
      if ( bytes[0] )
      {
        v55 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  bytes[0],
                  v54,
                  0));
        SecTrustSetOCSPResponse(trust, v55);
        objc_release(v55);
      }
    }
    if ( (unsigned int)sub_10051E77C(2, 12, 0, 0) )
    {
      bytes[0] = 0;
      if ( SecTrustEvaluateWithError(trust, (CFErrorRef *)bytes) )
        goto LABEL_58;
      if ( bytes[0] )
      {
        *a4 = CFErrorGetCode((CFErrorRef)bytes[0]);
        v56 = bytes[0];
        if ( bytes[0] )
        {
          bytes[0] = 0;
          CFRelease(v56);
        }
      }
    }
    else
    {
      v57 = SecTrustEvaluate(trust, &result);
      *a4 = v57;
      if ( !v57 )
LABEL_58:
        result = kSecTrustResultUnspecified;
    }
    v58 = *a4;
    if ( (v53 & 1) == 0 || v58 != -25318 && result != kSecTrustResultRecoverableTrustFailure )
      break;
    v59 = trust;
    if ( trust )
    {
      trust = 0;
      CFRelease(v59);
    }
    v60 = SecTrustCreateWithCertificates(certificates, SSL, &trust);
    v53 = 0;
    *a4 = v60;
    v52 = 1;
    if ( v60 )
      goto LABEL_41;
  }
  if ( v58 != -67602 )
    goto LABEL_41;
  v63 = (const char *)-[__CFString UTF8String](objc_retainAutorelease(v40), "UTF8String");
  if ( !v63 )
    goto LABEL_41;
  v64 = v63;
  v65 = inet_pton(2, v63, bytes) == 1 ? 4 : 16 * (inet_pton(30, v64, bytes) == 1);
  v66 = sub_1002EBC68(v24);
  if ( !v66 )
    goto LABEL_41;
  v67 = v66;
  v96 = SSL;
  v97 = v40;
  v68 = 0;
  __s = (char *)v64;
  v99 = 1;
  v98 = v66;
LABEL_81:
  v69 = sub_1002EBD10(v24, v68);
  v104 = 0;
  v70 = sub_1002FFC24(v69, 85, 0, 0);
  if ( v70 )
  {
    v71 = v70;
    v72 = sub_1002EBC68(v70);
    if ( !v72 )
    {
      sub_1002F8168(v71);
      goto LABEL_106;
    }
    v73 = v72;
    v74 = 0;
    v75 = 1;
    while ( 1 )
    {
      v76 = sub_1002EBD10(v71, v74);
      v77 = v76;
      v78 = *(_DWORD *)v76;
      if ( v65 || v78 != 2 )
      {
        if ( v65 )
        {
          if ( v78 == 7 )
          {
            v83 = (const void *)sub_1002537C0(*(_QWORD *)(v76 + 8));
            if ( (unsigned int)sub_100267698(*(_QWORD *)(v77 + 8)) == v65 && !memcmp(v83, bytes, v65) )
            {
LABEL_95:
              sub_1002F8168(v71);
              v67 = v98;
              if ( v75 )
                goto LABEL_117;
LABEL_106:
              v99 = v67 > ++v68;
              if ( v68 == v67 )
                goto LABEL_117;
              goto LABEL_81;
            }
          }
        }
      }
      else
      {
        v79 = (const char *)sub_1002537C0(*(_QWORD *)(v76 + 8));
        v80 = sub_100267698(*(_QWORD *)(v77 + 8));
        if ( v80 >= 1 )
        {
          v81 = v80;
          if ( strlen(v79) == v80 )
          {
            v82 = strlen(__s);
            if ( (sub_1002334FC(__s, v82, v79, v81) & 1) != 0 )
              goto LABEL_95;
          }
        }
      }
      v75 = ++v74 < v73;
      if ( v73 == v74 )
        goto LABEL_95;
    }
  }
  if ( v65 )
    goto LABEL_106;
  v84 = sub_1002FF85C(v69);
  if ( !v84 )
    goto LABEL_106;
  v85 = v84;
  v86 = 0xFFFFFFFFLL;
  do
  {
    v87 = v86;
    v86 = sub_100305EB0(v85, 13, v86);
  }
  while ( (v86 & 0x80000000) == 0 );
  if ( (v87 & 0x80000000) != 0 )
    goto LABEL_106;
  v88 = sub_100305DEC(v85, v87);
  v89 = sub_100305DB4(v88);
  if ( !v89 )
    goto LABEL_106;
  v90 = v89;
  v91 = sub_10029BC10();
  if ( v91 == 12 )
  {
    v92 = sub_100267698(v90);
    v93 = (const char *)sub_1002537C0(v90);
    v104 = v93;
  }
  else
  {
    v92 = sub_100298C78(&v104, v90);
    v93 = v104;
  }
  v94 = 0;
  if ( v92 >= 1 && v93 )
  {
    if ( strlen(v93) == v92 )
    {
      v95 = strlen(__s);
      v94 = sub_1002334FC(__s, v95, v93, (unsigned int)v92);
    }
    else
    {
      v94 = 0;
    }
  }
  if ( v91 != 12 )
    sub_1002DC00C(v104);
  if ( (v94 & 1) == 0 )
    goto LABEL_106;
LABEL_117:
  SSL = v96;
  v40 = v97;
  if ( v99 )
  {
    result = kSecTrustResultUnspecified;
    *a4 = 0;
  }
LABEL_41:
  v51 = trust;
  if ( trust )
  {
    trust = 0;
    CFRelease(v51);
  }
  if ( SSL )
    CFRelease(SSL);
  if ( *a4 )
    v24 = 0;
  else
    v24 = result == kSecTrustResultProceed || result == kSecTrustResultUnspecified;
  objc_release(certificates);
  objc_release(v40);
  return v24;
}
