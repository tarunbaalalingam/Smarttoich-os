# Security and User Management

The application supports up to 24 local classroom profiles with Teacher or Student labels. Each profile has a minimum 10-character passphrase stored only as a salted PBKDF2-SHA-256 digest. The profile JSON file is written atomically and restricted to the current operating-system user where file permissions are supported.

These profiles organize SmartTouch content only. They are not Linux accounts, do not enforce operating-system permissions, and are not accepted by Classroom Bridge or other network services. Linux account administration and OS session authentication remain the responsibility of the base distribution.
