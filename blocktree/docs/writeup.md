# Blockchain for Carbon Calculator

This work is funded by the [STFC Food Network+](https://www.stfcfoodnetwork.org/).  It is associated with a project led
by Dr Sushma Kumari at the University of Hull, UK.

## Overview

This repository contains a prototype PoC demonstrator of a "blockchain" for carbon calculator.

The intention is to have a "smart contracts" environment wherein each participant can make a statement about their
CO<sub>2</sub> emissions which is then validated (or not) by their peers.

The original proposal was to use Ethereum as the blockchain implementation.  While this would certainly be possible, it
has a number of drawbacks:

* Complexity - not every feature of Ethereum is needed, or of the smart contracts

* Distributed ledger - the DL functionality of blockchain is wasteful, even if Ethereum has switched to proof of stake
  rather than proof of work

* A PoC does not have to be cryptographically secure.  Rather, a simpler format that can be demonstrated is often more
  helpful.

* Costs to participants. Where Ethereum uses "gas" to process smart, contracts at a cost to people who submit things for
  processing, this business model would be counterproductive to our use case.  Rather, we wish to incentivise and reward
  users for using the calculator rather

## Simple Use Cases

### Personas

* Submitters of contracts

* Signers of contracts

* Blockchain operator

### User stories, simplified

1. A person registers with the blockchain

2. A person submits a smart contract to the blockchain

3. A user is invited to sign a smart contract

4. A user smart contract is completed

5. A smart contract is not signed by at least one user who is required
   to sign

## Technical requirements

The 

## Design principles



## Messaging

As a part of the carbon calculator implementation, it is necessary for participants to communicate with the blockchain
-- submit contracts or sign contracts -- and for the blockchain to notify users.  In a more generic scenario, there are
further requirements for communication.

We could do this by implementing a messaging protocol on top of the blockchain.  However, it would be much better to use
an existing messaging protocol like MQTT which we have used in the past for food projects.  One would set the delivery
options to guaranteed delivery and let the protocol sort it out.

As a consequence, everyone needs a "topic" -- an address in the MQTT namespace, and we need a separate participant
running the hub.  We usually run the hub in a public cloud, like Azure, to avoid having to mess with firewalls.


## Blockchain Implementation

This section documents the implementation, particularly where it
differs from using Ethereum.


* There is no expensive mining: no proofs of work, stake or anything else expensive.
* Consequently, we can afford to have one transaction per block.

The last point is important.  A valid transaction will never be rejected by the server because it did not have enough
gas; and it will never be on hold waiting to be added to a block.  Once the server has received the transaction and has
validated the sender's signature, the transaction is added to the blockchain and published.

### Security

For didactic reasons, we are using an insecure hash to demonstrate the blockchain.  Obviously, in a production scenario,
the has implementation can be swapped out for a secure one.  Similarly, in a production environment, every transaction
submitted to the blockchain will be signed by the submitter using their private key (see the section on User Identity)

### Blockchain addresses

The major difference between this implementation and the original Ethereum design is addresses.  In Ethereum, both users
and contracts have addresses.  Numbering blocks from zero and counting up, starting with the genesis block, we have an
identifier for every user and contract provided we implement users as contracts.  In other words, users who join the
system register themselves by submitting a kind of contract to the chain.  Notice that in the blockchain, only leaf
nodes are counted.

The disadvantage with this approach is that, since everything is a transaction, we have to search all the transactions
to find the identifier of a user or contract if we look up by name.  A second -- unavoidable -- disadvantage is that a
contract is also updated as a transaction, so exists in several locations.

#### Example

Suppose we have a contract

```
80 CONTRACT(a,b)
```

which in the context of the food project is a shorthand for a contract at position 80 in the blockchain which can be
validated by user A and user B.  Suppose A and B are notified of the existence of the contract.  At some point A picks up the contract and adds their signature

```
91 CONTRACT(A,b)
```

and submits it back to the blockchain and it becomes position 91.  At this point, the blockchain will notify B that the
contract has been updated.  However, B has also picked up the original contract at position 80 and signs it

```
94 CONTRACT(a,B)
```

Both parties have signed the contract but there is no contract with both signatures.  (In Ethereum, the contract would
probably just have a mapping of user addresses to a boolean indicating whether that user has signed the contract or
not.)

A simple workaround used by the food network project is to notify users in order, so only A will be notified initially,
and once signed, i.e. entry 91 has been created as above, B will be notified.  Obviously in our implementation, we can
choose to notify whomever we want in the order we want.


### Process

In the following, a single upper case letter denotes a user identifier.  A lower case letter is a placeholder for the
user, e.g. to sign a contract or to notify the user via an event.

Everything described here is in high level descriptions, though these could be thought of as macros in Solidity which
expand into the actual contract, as is done in Ethereum.

#### User identity and keys

Every user of the system needs to generate a public/private key pair and register themselves with the blockchain.
Registration is done using a macro described in the next section.

In practice a user will have a name.

#### List of contract macros



#### Bootstrapping and operating the blockchain

1. In the genesis block, the blockchain operator registers themselves.

