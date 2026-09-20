// -[DLWServer last] @ 0x100061b3c
id __cdecl -[DLWServer last](DLWServer *self, SEL a2)
{
  DLWServer *v2; // x20
  DLWServer *v3; // x19
  DLWServer *v4; // x21
  DLWServer *v5; // x0

  v2 = objc_retain(self);
  v3 = 0;
  while ( 1 )
  {
    v4 = v3;
    v3 = objc_retain(v2);
    objc_release(v4);
    if ( -[DLWServer supportsMux](v3, "supportsMux") )
      break;
    v2 = (DLWServer *)objc_retainAutoreleasedReturnValue(-[DLWServer forward](v3, "forward"));
    objc_release(v3);
    if ( !v2 )
    {
      v5 = 0;
      goto LABEL_6;
    }
  }
  v5 = v3;
LABEL_6:
  objc_release(v5);
  return objc_autoreleaseReturnValue(v3);
}
