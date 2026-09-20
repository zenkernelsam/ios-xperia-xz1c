// sub_100162B68 @ 0x100162b68
char *__fastcall sub_100162B68(void *a1)
{
  id v1; // x19
  char *v2; // x20

  v1 = objc_retain(a1);
  if ( objc_msgSend(v1, "length") )
    v2 = strdup((const char *)objc_msgSend(objc_retainAutorelease(v1), "UTF8String"));
  else
    v2 = 0;
  objc_release(v1);
  return v2;
}
