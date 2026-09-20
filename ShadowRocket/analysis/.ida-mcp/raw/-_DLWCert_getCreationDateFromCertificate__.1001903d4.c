// -[DLWCert getCreationDateFromCertificate:] @ 0x1001903d4
id __cdecl -[DLWCert getCreationDateFromCertificate:](DLWCert *self, SEL a2, x509_st *a3)
{
  if ( a3 )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWCert getDateFromASN1Time:](self, "getDateFromASN1Time:", sub_1003013B0(a3, a2))));
  else
    return objc_autoreleaseReturnValue(0);
}
