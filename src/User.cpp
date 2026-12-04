#include "User.hpp"
#include "Channel.hpp"
#include <unistd.h>     // close()
#include <sys/socket.h> // send/recv
#include <iostream>     // std::cout
#include <cerrno>       // errno, EAGAIN, EWOULDBLOCK

User::User() : fd_(-1), out_overflow_(false),
			   user_name_(""), nickname_(""),
			   real_name_(""), host_name_(""),
			   is_registered_(false), has_user_(false),
			   has_nick_(false), pass_ok_(false) {
	this->last_activity_ = time(NULL);
}

User::User(int user_fd) : fd_(user_fd), out_overflow_(false),
						  user_name_(""), nickname_(""),
						  real_name_(""), host_name_(""),
						  is_registered_(false), has_user_(false),
						  has_nick_(false), pass_ok_(false) {
	this->last_activity_ = time(NULL);
}

User::User(const User& src) : fd_(src.fd_), out_buffer_(src.out_buffer_),
							   out_overflow_(src.out_overflow_),
							   user_name_(src.user_name_), nickname_(src.nickname_),
							   real_name_(src.real_name_), host_name_(src.host_name_),
							   joined_channels_(src.joined_channels_),
							   is_registered_(src.is_registered_), has_user_(src.has_user_),
							   has_nick_(src.has_nick_), pass_ok_(src.pass_ok_),
							   last_activity_(src.last_activity_) {
	this->buffer_ = src.buffer_;
}

User& User::operator=(const User& src) {
	if (this == &src)
		return *this;
	this->fd_ = src.fd_;
	this->out_buffer_ = src.out_buffer_;
	this->out_overflow_ = src.out_overflow_;
	this->user_name_ = src.user_name_;
	this->nickname_ = src.nickname_;
	this->real_name_ = src.real_name_;
	this->host_name_ = src.host_name_;
	this->joined_channels_ = src.joined_channels_;
	this->is_registered_ = src.is_registered_;
	this->has_user_ = src.has_user_;
	this->has_nick_ = src.has_nick_;
	this->pass_ok_ = src.pass_ok_;
	this->last_activity_ = src.last_activity_;
	this->buffer_ = src.buffer_;
	return *this;
}

User::~User() {}


/* GETTERS */

std::string User::getUserName() const { return this->user_name_; }

std::string User::getFullname() const { return this->real_name_; }

std::string User::getNickname() const { return this->nickname_; }

std::string User::getHostName() const { return this->host_name_; }

int User::getFd() const { return this->fd_; }

bool User::isRegistered() const { return this->is_registered_; }

bool User::getHasNick() const { return this->has_nick_; }

bool User::getHasUser() const { return this->has_user_; }

bool User::getPassOK() const { return this->pass_ok_; }

const std::map<std::string, Channel*>& User::getJoinedChannels() const
{
	return this->joined_channels_;
}

time_t User::getLastActivity() const { return this->last_activity_; }

/* SETTERS */

void User::setUserName(std::string userName) { this->user_name_ = userName; }

void User::setNickname(std::string nickname) { this->nickname_ = nickname; }

void User::setRealName(std::string realName) { this->real_name_ = realName; }

void User::setHostmask(std::string hostmask) { this->host_name_ = hostmask; }

void User::setRegistered(bool flag) { this->is_registered_ = flag; }

void User::setHasUser(bool flag) { this->has_user_ = flag; }

void User::setHasNick(bool flag) { this->has_nick_ = flag; }

void User::setPassOK(bool flag) { this->pass_ok_ = flag; }

/* OUTPUT QUEUE */

// Append raw bytes. Never touches the socket: the data is written later by
// flushOutput(), which only runs after poll() reports POLLOUT on fd_.
void User::queueOutput(const std::string& data) {
	if (this->out_overflow_)
		return;
	if (this->out_buffer_.size() + data.size() > MAX_SENDQ) {
		// Client is not draining. Mark it; Server::run() will disconnect it.
		this->out_overflow_ = true;
		return;
	}
	this->out_buffer_ += data;
}

bool User::hasPendingOutput() const { return !this->out_buffer_.empty(); }

bool User::hasOutputOverflow() const { return this->out_overflow_; }

// The ONLY send() in the program. Callers must have seen POLLOUT on fd_.
int User::flushOutput() {
	if (this->out_buffer_.empty())
		return 0;

	// ssize_t send(A. socket_fd, B. buf_address, C. len_of_buf, D. flag);
	ssize_t sent = send(this->fd_, this->out_buffer_.c_str(), this->out_buffer_.size(), 0);

	if (sent > 0) {
		// A short write is normal: drop what left and keep the rest queued.
		this->out_buffer_.erase(0, static_cast<size_t>(sent));
		return 0;
	}
	if (sent < 0) {
		return -1; // EPIPE / ECONNRESET / etc: connection is dead
	}
	return 0;
}

/* METHODS */
void User::reply(std::string msg) {
	this->queueOutput(msg + "\r\n");
}

void User::joinChannel(Channel* channel)
{
	this->joined_channels_[channel->getChannelName()] = channel;
}

void User::leaveChannel(Channel* channel)
{
	this->joined_channels_.erase(channel->getChannelName());
}

void User::updateActivity()
{
	this->last_activity_ = time(NULL);
}

