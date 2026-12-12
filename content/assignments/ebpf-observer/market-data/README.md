The producers in all of the implementations read sequentially from the `updates.txt` file,parse the data into a `packetData` struct and sends the structure to the consumer.

```c
struct packetData {
    struct timespec timestamp
    unsigned int price
    char symbol[7]
}
```

The consumer reads the data and updates the hashmap internally (adds the symbol if it is not already present or just updates the price if it is).

**Note:** `timespec` is present in the structure and sent, but it is not store into the hashmap (nothing is done with it currently).

## Tests

All of tests have the following format:

* one update per line
* each update follows the format `SYMBOL PRICE\n`
* one extra line at the end of the file with just a `'\n'` to mark the finalization of the file

For the SHM implementation, a circular buffer has been used and some syncronization mechanisms.

**Note:**

* currently the path to the test is hardcoded to be inside `market-data` directory
* the producer always has to start first when testing
