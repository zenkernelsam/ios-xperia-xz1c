// -[DLWServer forward] @ 0x10006160c
id __cdecl -[DLWServer forward](DLWServer *self, SEL a2)
{
  id v3; // x0

  if ( -[DLWServer supportsL3](self, "supportsL3") )
    v3 = 0;
  else
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer rawForward](self, "rawForward"));
  return objc_autoreleaseReturnValue(v3);
}
