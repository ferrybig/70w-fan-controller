# instructions

## Testing the build

To test the build process, you can use the following commands:

```sh
make build
```

Note that the first run might take a bit longer if the Python virtual environment and PlatformIO need to be set up. Subsequent builds will be faster. if you are not sure if a timeout is caused by this, run `make setup` first to ensure the environment is ready.

The build command also runs the linter and unit tests. If everything is set up correctly, you should see output indicating a successful build.

Avoid running `make upload`, as it uploads the code. The user should have time to review the code before uploading.
