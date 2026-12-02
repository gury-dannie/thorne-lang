# Syntax:
```cpp
// Comment

/// <type> - if not explicit => auto.
let <type> a = 0.0; // f64

// Loops:
for <name> in <start>..<end>..<step> {}
while <condition> {}
loop {} // infinite loop

// Functions:
/// <type> - if not explicit => void.
func <name>() <type> {}

// OOP & Struct
struct <name> {
    <type> <field_name>;
}

class <name> : <heritage> {
    private {
        // Something.
    }
    public {
        // Something.
    }
}
```