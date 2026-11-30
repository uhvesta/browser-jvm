---
title: Running jars
---

# Running jars

Add a jar with **Upload**, open it and press **Run**. Or type the command in the terminal:

```bash
java -jar app.jar --verbose input.txt
java -cp app.jar:dep.jar com.example.Main
```

A jar runs if it needs only the modules the [browser JDK](limitations.md#modules) has. Pure Java libraries and command-line tools usually qualify. Files the program writes under `/work` appear in the workspace when it exits.

## Build a jar

```bash
javac -d out src/com/example/*.java
jar cfe app.jar com.example.Main -C out .
java -jar app.jar
```

## Inspect classes

```bash
jar tf app.jar
javap -c -p Main.class
jdeps app.jar
```
