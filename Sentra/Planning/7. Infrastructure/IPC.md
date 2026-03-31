### POSIX Pipes / Named Pipes (N | Shitty topology)
#### Pro
- A linux native tool
- Extremely light weight being made for unidirectional communication
- Very simple concept to make use of which could be great for early dev of a linear pipeline
#### Con
- Becomes cumbersome in many to many relationships / fanout where we have many consumers for a single producer
- Dumb byte streams isnt exactly safe and highly depends on making sure both ends are using the same type through happenstance
- Heavily ties to process lifetime

### Unix Domain Sockets (Y | Needs bootstrapping though)
#### Pro
- Localised TCP behaviour makes the server and client topology work.
- Bidirectional communication
- Easily managed life cycle
- Better actor as a services exposed endpoint going with out idea of opaque modules communicating via interfaces
#### Con
- Still dont know within the communication tech where the message starts or ends.
- Still dumb byte stream relying on happenstance that the data types are right
- There are routing rules that need to be created
- You can bootstrap to create a topic / subscription model

### ZeroMQ (N | Alot is hidden which goes against our visibility NFR)
#### Pro
- Atomic messages so timing and linearity of a distributed system becomes easier
- Automatically handles re connection
- Queues messages while reconnecting
- Less life cycle code
- Publish / Subscribe model
- Push / Pull (pipeline) model also supported
- Request / Response model
#### Con
- Still no message structure so we need to define some things
-  No guarantee of delivery
- A library meaning much control and visibility is taken away

### JSON (N | too sloppy)
#### Pro
- No setup (tech stack wise)
- Easily readable meaning easily debuggable and goes with our visibility NFR
- Flexible
- Easily changed for iterations
#### Con
- No strict contract allowing for typos
- Larger sizes for each message
- strings are shit to parse
- Drift from a schema over time as the system evolves
### Protobuf (Y | Needs debugging tools built)
#### Pro
- Strong contracts with compile time guarantees!
- binary formatting is efficient to move
- Evolving the message safely with versioning
#### Con
- Setup overhead needing .proto files
- Isnt readable needing debug tools
- Goes against out visibility NFR
- The lack of flexibility hinders rapid experimentation