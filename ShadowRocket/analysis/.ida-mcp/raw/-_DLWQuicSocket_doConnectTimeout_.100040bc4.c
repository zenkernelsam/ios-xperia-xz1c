// -[DLWQuicSocket doConnectTimeout] @ 0x100040bc4
void __cdecl -[DLWQuicSocket doConnectTimeout](DLWQuicSocket *self, SEL a2)
{
  id v3; // x20

  -[DLWQuicSocket endConnectTimeout](self, "endConnectTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket connectTimeoutError](self, "connectTimeoutError"));
  -[DLWQuicSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}
