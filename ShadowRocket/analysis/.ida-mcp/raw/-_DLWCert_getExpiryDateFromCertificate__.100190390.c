// -[DLWCert getExpiryDateFromCertificate:] @ 0x100190390
id __cdecl -[DLWCert getExpiryDateFromCertificate:](DLWCert *self, SEL a2, x509_st *a3)
{
  if ( a3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWCert getDateFromASN1Time:](self, "getDateFromASN1Time:", sub_1003013C8(a3, a2))));
  else
    return objc_autoreleaseReturnValue(0);
}
