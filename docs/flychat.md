# Flychat Documentation

December 7, 2026  
Disclaimer: this software is provided as-is. It's your own darn fault for using it.
Copyright 2026 by Drew Gislason. All rights reserved.  

@defgroup  flychat - A simple text-only chat that works with flyserver

flychat is an encrypted a text chat and server. The "fly" is a geek reference to FireFly, a space
western TV show.

## Flychat Client

Flychat lets you send single line messages to your colleagues and friends who are currently logged
into a flychat server. Flychat is not trying to be a replacement for iMessage or Instagram, but
simply a quick form of communication in an office or with fiends across the world who happen to be
logged-in at the same time.

When a user logs in, the single last message was sent to that user will be sent to him or her at
the time of login.

Messages are sent to #topics, which are like message boards. Messages are received by all users
following a #topic (but not by the sender, since the sender already knows what he or she sent).

The default #topic after login is #all, which is all users logged-in. You can also send messages to
the #admin topic if you want to contact only administrators. All other #topics are invented by
users. Topics are not case sensitive: #BIRDS is the same as #birds or #Birds.

You can connect the flychat client to any flyserver (host and port, IPv6 or IPv4). The cmdline help
is shown below.

```
$ flychat --help
flychat [host] [-p#] [-6]

host   ipv6 (e.g. ::1 or 172.16.14.214
-p#    e.g. -p5000\
-6     IPv6 (default IPv4)
```

The prompt tells you what topic you're sending to. If no topic is listed, you are not logged-in.

A basic session can be found below. Press Ctrl-C to exit the chat.

```
$ flychat
Welcome to flychat. Log-in by typing `:login user pwd`

>:login myname mypassword
myname logged in
> send this message to all users
> #birds send this message to topic #birds
#birds> #gossip send this message to private topic #gossip
#gossip> did you hear about the bird that flew into the office?
#gossip-@drewg: Yeah, I'm the one who caught it and let it out
#gossip> #all
>
quit flychat
$
```

You can also send a message direct to a single user with the `@username` prefix. Similar to a
topic, but no one else can follow usernames.

```
#all> @drewg Hey, Drew, lunch?
@drewg: Sure, burritos?
@drewg> Sounds good!
```

You receive messages from all #topics you are following. You can follow and unfollow any #topics
you wish. Some #topics can even be private, requiring a special password to follow. These features
are accessed with commands.

Commands are a special kind of message and begin with a colon ':', followed by parameters, some of
which may be {optional}.

Command    | Priv  | Parameter(s)               | Description
---------- | ----- | -------------------------- | -----------
:login     | all   | username pwd {description} | logs user into the flyserver
:msg       | all   | {#topic} message           | send message
:whoami    | all   |                            | returns username, privelege
:setpwd    | all   | oldPwd newPwd              | sets the password to a new password
:setdesc   | all   | description                | changes user's description
:newtopic  | all   | #topic {:pwd} description  | create a #topic, with optional private password
:following | all   |                            | list #topics you are following
:follow    | all   | #topic {pwd}               | follow a #topic, may need password
:unfollow  | all   | #topic                     | stop following a #topic, wildcards allowed
:topics    | all   | {filter}                   | find #topics you might want to follow
:users     | all   | {filter}                   | find @users you may want to chat with

Any user can create new #topics. To make them private, choose a password, otherwise #topics are
public. Even admins can't follow private #topics unless they know the password. Only the admin can
kill (delete) #topics.

## Flychat Admin

Administrative users have some extra priveleges and commands.

Admin commands are:

Command    | Priv  | Parameter(s)                  | Description
---------- | ----- | ----------------------------- | -----------
:create    | admin | username pwd {:a} description | creates a user with password and privelege
:remove    | admin | username                      | removes a user
:killtopic | admin | #topic                        | deletes a topic
:save      | admin |                               | saves user and topic YAML files       


## Flychat Server

The Flychat flserver keeps track of users, topics and passwords. It is the arbiter receiving and
then distributing messages to all logged-in users.

  A set of simple YAML files 

  Fly server uses a couple of VERY

  The administrator is the 1st user to sign in. By changing the YAML file on the server's system,
  others can be assigned admin status. This means flychat is only as secure as your server.

  Only admins can add users. Without modification, this is not suitable for a self-signup chat.

## YAML Files

flyserver uses YAML files to keep track of users and topics. Below is the user YAML file, called
`flyusers.yaml`.

```
ChatUsers:
  drew:
    pwd: portimer
    description: A really great guy
    admin: TRUE
    following:
      - admin
      - all
      - birds
      - hidden
      - whatever
  alicia:
    pwd: cats
    description: an excellent wife, who can find?
    admin: FALSE
    following:
      - all
      - birds
      - hidden
```

The topics YAML file `flytopics.yaml` looks like:

```
ChatTopics:
  admin:
    description: administrators
  all:
    description: everyone
  birds:
    description: anything to do with birds
  hidden:
    pwd: pwd
    description: password protected
```

flyclient uses a YAML file called `flychat.yaml` to keep track of server IP and port.

```
ChatServer:
  host: 192.168.1.102
  port: 4242
```

## Packet Format

The packet format is as follows: `user,cmd,content`, where `content` varies by command or response.
The server status codes: `200 OK`, `404 NOT FOUND`, and `507 INSUFFICIENT STORAGE`. The last one
is for when the server is full (hit max users, topics, etc...)

Below is a normal session with a few commands:

```
user,:login,user pwd                ->
                                    <- user,:login,200 OK
user,:msg,#all hello world          ->
user,:msg,#birds hello bird people  ->
                                    <- user2,:msg,#birds hello back
user,:msg,@user2 hello user2        ->
                                    <- user2,:msg,@user1 hello back
user,:msg,#badtopic hello           ->
                                    <- user,:msg,404 NOT FOUND
user,:whoami,                       ->
                                    <- user,:whoami,user (admin) - description
user,:newtopic,#aliens              ->
                                    <- user,:newtopic,200 OK
```

Note: the above packet format is the unencrypted payload of the secure packet.

### Security

Every packet is encrypted using AES-256 CTR mode.

Each user has a password. This is hashed into a a key and used for all packets. A random nonce is
generated as part of the :login process and is used to further encrypt the data so that, from
session to session, the same packet is encrypted differently than from the last session.

Any message sent out to multiple users comes in to the server encrypted by the sending user, then
it's separately encrypted by each user's key/nonce so no message is encrypted the same
(essentially one-time-pad).

The following is the encrypted packet format

```
  ^user,counter,len,[encrypted_data]
```

In the case of an invalid user or an invalid security key from the chat client, the response from
the server will look like. 

```
  ^user,counter,len,404 NOT FOUND
```

The `^` is used to resync if the input stream is somehow corrupted on that TCP connection (e.g. a
bad actor, or a partial packet is received by server or client when the other side disconnects).
