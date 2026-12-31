#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Role {
    User,
    Admin,
}

#[derive(Debug, Clone)]
pub struct Session {
    pub username: String,
    pub role: Role,
    pub client_name: String,
    pub expires_at: u64,
}

#[derive(Debug, Clone)]
pub struct TokenPair {
    pub token: String,
    pub role: Role,
    pub expires_at: u64,
}

#[derive(Debug, Clone)]
pub struct AccountDto {
    pub username: String,
    pub role: Role,
    pub updated_at: u64,
}
